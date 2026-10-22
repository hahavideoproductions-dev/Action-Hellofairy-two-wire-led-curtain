"""Offline V13 generated/context timing model, adapted from the lab audit."""
from pathlib import Path
import re,hashlib
import numpy as np
from signal_analysis import analyze,read_sr
ROOT=Path(__file__).resolve().parents[1]

def summarize(v):
    a=np.asarray(v,dtype=float)
    return None if not len(a) else dict(count=len(a),min=float(a.min()),median=float(np.median(a)),max=float(a.max()))

def audit(path):
    signal,hz,_=read_sr(path,0)
    a=analyze(path,bit=0)
    starts=np.r_[0,np.flatnonzero(signal[1:]!=signal[:-1])+1]
    runs=np.diff(np.r_[starts,len(signal)]);levels=signal[starts]
    markers=np.flatnonzero((levels==0)&(runs/hz*1e6>=20)&(runs/hz*1e6<=60))
    text=(ROOT/'firmware/esp32c3/led_gordijn_signal_lab_v13_c3/capture_data.h').read_text()
    source=np.array([int(s) for s in re.findall(r'\d+',re.search(r'uint16_t capture_red_first\[\].*?\{(.*?)\};',text,re.S)[1])],dtype=np.int64)
    records=[];last_full=None;prefix_checks=[]
    for left,right in zip(markers,markers[1:]):
        count=int(right-left)
        entry=dict(start_sample=int(starts[left]),start_ms=float(starts[left]*1000/hz),run_count=count,duration_us=float((starts[right]-starts[left])*1e6/hz))
        if count==2:
            expected=source[31700:31702].copy();entry['type']='context_boundary_guard'
        elif count in (19234,12466):
            n=400 if count==19234 else 259;offset=0 if n==400 else 19234
            expected=source[offset:offset+count].copy()
            high=left+33+np.arange(n*24)*2
            bits=(runs[high]/hz*1e6>3.833333).astype(np.uint8)
            rgb=np.packbits(bits).reshape(n,3)
            entry.update(type='full' if n==400 else 'prefix',pixels=n,max_channel=int(rgb.max()),rgb_sha256=hashlib.sha256(rgb.tobytes()).hexdigest())
            header=np.packbits((runs[left+1+np.arange(16)*2]/hz*1e6>3.833333).astype(np.uint8)).tolist()
            entry['header']=header
            index=33+np.arange(n*24)*2
            changed=(expected[index]>46)!=bits
            expected[index[changed]]=np.where(bits[changed],59,35)
            expected[index[changed]+1]=np.where(bits[changed],66,28)
            if n==400:last_full=rgb
            elif last_full is not None:
                prefix_checks.append(bool(np.array_equal(last_full[:259],rgb)))
                entry['matches_previous_full_prefix']=prefix_checks[-1]
        else:
            entry.update(type='UNEXPECTED_BLOCK');records.append(entry);continue
        observed=(starts[left:right+1]-starts[left])*1e6/hz
        best=None
        for phase in range(3):
            edges=np.r_[0,np.cumsum(expected)]+phase
            ticks=(edges*10+1)//3-(phase*10+1)//3
            ideal=ticks/40
            scale=float(np.dot(ideal,observed)/np.dot(ideal,ideal))
            residual=observed-ideal*scale
            score=float(np.mean(residual**2))
            if best is None or score<best[0]:best=(score,scale,residual,phase)
        entry.update(apparent_clock_difference_ppm=(best[1]-1)*1e6,max_fitted_edge_error_us=float(np.max(np.abs(best[2]))),rounding_phase=best[3])
        records.append(entry)
    body=[r for r in records if r['type'] in ('full','prefix')]
    internal_gaps=[g for g in a['gaps'] if not g['touches_capture_edge']]
    a.update(timing_model='Decoded payload re-encoded with unchanged V13 original symbol widths; fit each block for relative clock scale; D0 drain, gate inverse',blocks=records,
             full_frame_count=sum(r['type']=='full' for r in records),prefix_count=sum(r['type']=='prefix' for r in records),prefix_matches=prefix_checks,
             unexpected_blocks=sum(r['type']=='UNEXPECTED_BLOCK' for r in records),internal_gaps=internal_gaps,
             fitted_edge_error_us=summarize([r['max_fitted_edge_error_us'] for r in body]),
             relative_clock_ppm=summarize([r['apparent_clock_difference_ppm'] for r in body]),
             start_line=dict(drain=int(signal[0]),inferred_gate=1-int(signal[0])),end_line=dict(drain=int(signal[-1]),inferred_gate=1-int(signal[-1])))
    a['no_anomaly_in_captured_window']=bool(body and not internal_gaps and not a['unexpected_blocks'] and all(prefix_checks) and all(r['header']==[0,1] and r['max_channel']<=31 and r['max_fitted_edge_error_us']<=.25 for r in body))
    return a
