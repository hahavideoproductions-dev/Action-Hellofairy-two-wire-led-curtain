"""Offline drain-trace analysis; no hardware imports or side effects."""
from pathlib import Path
import collections, configparser, hashlib, json, re, zipfile
import numpy as np

def read_sr(path,bit=0):
    with zipfile.ZipFile(path) as z:
        c=configparser.ConfigParser();c.read_string(z.read('metadata').decode())
        d=c['device 1'];rate=d['samplerate'].strip()
        m=re.fullmatch(r'([\d.]+)\s*(Hz|kHz|MHz|GHz)',rate)
        if not m:raise ValueError('Unknown sample rate: '+rate)
        hz=float(m[1])*{'Hz':1,'kHz':1e3,'MHz':1e6,'GHz':1e9}[m[2]]
        unit=int(d.get('unitsize','1'))
        if unit!=1:raise ValueError('Only one-byte packed logic samples supported')
        names=sorted((n for n in z.namelist() if re.fullmatch(r'logic-1-\d+',n)),key=lambda n:int(n.rsplit('-',1)[1]))
        if not names:raise ValueError('No logic samples')
        raw=np.frombuffer(b''.join(z.read(n) for n in names),dtype=np.uint8)
        # Lab captures normalize the single enabled analyzer input to bit 0;
        # original eight-channel captures have the historical drain on D0.
        return (raw>>bit)&1,hz,dict(d)

def analyze(path,reference=None,bit=0):
    path=Path(path);raw,hz,metadata=read_sr(path,bit)
    if len(raw)<2:raise ValueError('Too few samples')
    s=np.r_[0,np.flatnonzero(raw[1:]!=raw[:-1])+1];d=np.diff(np.r_[s,len(raw)]);level=raw[s];us=d*1e6/hz
    markers=np.flatnonzero((level==0)&(us>=20)&(us<=60))
    gaps=np.flatnonzero(us>=100)
    result=dict(source=str(path.resolve()),sha256=hashlib.sha256(path.read_bytes()).hexdigest(),sample_rate=hz,analyzed_bit=bit,
        samples=len(raw),duration_ms=len(raw)*1000/hz,metadata=metadata,polarity='measured drain; inferred gate = drain XOR 1',
        marker_count=len(markers),markers_us=[float(x) for x in us[markers]],
        gaps=[dict(start_ms=float(s[i]*1000/hz),duration_ms=float(us[i]/1000),drain_level=int(level[i]),inferred_gate_level=1-int(level[i]),touches_capture_edge=bool(i==0 or i==len(d)-1)) for i in gaps],packets=[])
    ref=None
    if reference:
        refraw,refrate,_=read_sr(reference)
        rd=np.diff(np.r_[0,np.flatnonzero(refraw[1:]!=refraw[:-1])+1,len(refraw)])
        rl=refraw[np.r_[0,np.cumsum(rd)[:-1]]]
        rm=np.flatnonzero((rl==0)&(rd*1e6/refrate>=20)&(rd*1e6/refrate<=60))
        for a,b in zip(rm,rm[1:]):
            if b-a==19234:
                ref=(rd[np.arange(a+1,b-1,2)]*1e6/refrate>3.833333).astype(np.uint8)
                break
        if ref is None:raise ValueError('No complete frame in reference')
        result['reference']=dict(path=str(Path(reference).resolve()),sha256=hashlib.sha256(Path(reference).read_bytes()).hexdigest())
    for a,b in zip(markers,markers[1:]):
        if b-a<4:continue
        ix=np.arange(a+1,b-1,2)
        if not len(ix):continue
        record=dict(start_ms=float(s[a]*1000/hz),duration_ms=float((s[b]-s[a])*1000/hz),runs=int(b-a))
        valid=bool((b-a)%2==0 and np.all(level[ix]==1) and np.all(level[ix+1]==0))
        if not valid:record['error']='run alignment';result['packets'].append(record);continue
        hi,lo=us[ix],us[ix+1];bits=(hi>3.833333).astype(np.uint8)
        disagree=int(np.sum(bits!=(lo>3.833333)))
        # Data intervals must remain within measured bins with a 0.25 us
        # diagnostic margin; gap/guard intervals cannot masquerade as ones.
        good=np.where(bits==0,(hi>=2.5)&(hi<=3.25)&(lo>=2.0)&(lo<=2.667),
                      (hi>=4.58)&(hi<=5.25)&(lo>=5.167)&(lo<=5.917))
        payload=bits[16:];n=len(payload)//24
        record.update(bits=len(bits),header=np.packbits(bits[:16]).tolist(),pixels=n,residual_bits=len(payload)%24,
            high_low_disagreements=disagree,width_outliers=int(np.sum(~good)),
            valid_header=bool(len(bits)>=16 and np.packbits(bits[:16]).tolist()==[0,1]),
            rgb_sha256=hashlib.sha256(np.packbits(payload[:n*24]).tobytes()).hexdigest(),
            full_400=bool(len(bits)==9616 and disagree==0 and np.all(good)))
        record['matches_reference_prefix']=None if ref is None or len(bits)>len(ref) else bool(np.array_equal(bits,ref[:len(bits)]))
        if n:
            rgb=np.packbits(payload[:n*24]).reshape(-1,3)
            record['triplet_counts']=[dict(rgb=list(k),count=v) for k,v in collections.Counter(map(tuple,rgb.tolist())).most_common(6)]
        result['packets'].append(record)
    # Characterize all ordinary HIGH+LOW pairs; exclude capture-edge runs.
    ix=np.flatnonzero((level[:-1]==1)&(np.arange(len(d)-1)>0)&(np.arange(len(d)-1)<len(d)-2)&(us[:-1]<10)&(us[1:]<10))
    result['width_statistics']={}
    for value,name in [(0,'zero'),(1,'one')]:
        j=ix[(us[ix]>3.833333)==value]
        if len(j):
            result['width_statistics'][name]={k:dict(count=len(v),min=float(v.min()),p01=float(np.percentile(v,1)),median=float(np.median(v)),p99=float(np.percentile(v,99)),max=float(v.max())) for k,v in [('drain_high_us',us[j]),('drain_low_us',us[j+1]),('period_us',us[j]+us[j+1])]}
    frames=[p for p in result['packets'] if p.get('full_400') and p.get('valid_header')]
    result['complete_frames']=len(frames)
    result['frame_hashes']=dict(collections.Counter(p['rgb_sha256'] for p in frames))
    result['reference_matching_full_frames']=sum(p['matches_reference_prefix'] is True for p in frames)
    if result['gaps']:
        gap=result['gaps'][0];start=gap['start_ms'];end=start+gap['duration_ms']
        before=[p for p in frames if p['start_ms']+p['duration_ms']<=start+.01]
        after=[p for p in frames if p['start_ms']>=end-.01]
        result['before_after_gap']=dict(before_frames=len(before),after_frames=len(after),before_hashes=sorted(set(p['rgb_sha256'] for p in before)),after_hashes=sorted(set(p['rgb_sha256'] for p in after)),after_all_match_reference=bool(after and all(p['matches_reference_prefix'] is True for p in after)))
    return result
