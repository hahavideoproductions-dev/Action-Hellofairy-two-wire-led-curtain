# Provenance and publication notes

## Project material

The owner requested a public research package and selected the MIT License for project-authored code and documentation. The project includes contributed raw waveform captures. Firmware source was developed through the project's own measurements and AI-assisted work; it is not a dump of the original controller firmware.

The standard license text follows the [Open Source Initiative MIT license](https://opensource.org/license/mit). The collective contributor credit avoids publishing a local computer account name as an author. The repository owner can add a preferred public name or acknowledgments before publication.

## Preserved evidence

- The nine original `.sr` archives are byte-identical copies. Their SHA256 values are in the original analysis and [capture provenance](../evidence/capture-provenance.json).
- The public firmware differs from the preserved source only in Wi-Fi configuration/AP initialization and the required GPIO-independent Wi-Fi API include. Original and publication hashes, plus protected code fingerprints, are in [source provenance](../evidence/source-provenance.json). Timing, protocol, mapping, animation and web-page headers are unchanged. The owner’s source folders and running controller are not modified.
- Selected validation captures are unchanged. Their index records sample conditions and probe polarity.
- Copied JSON analyses retain their numbers, but local workspace/home paths are replaced with neutral placeholders. Recorded historical hashes may identify an explicitly derived trace rather than the shipped raw trace; consult the index.
- The offline publication tools adapt the project's existing capture decoder and V13 timing model. They do not include live USB/serial/camera control.

`MANIFEST_SHA256.json` identifies all files in this publication snapshot except itself. It is an integrity/provenance aid, not a cryptographic signature. Firmware is marked as binary-preserved by Git attributes so checkout newline conversion does not invalidate source provenance.

## Intentionally excluded

Private conversation exports, local saved web pages, home/curtain photographs, personal metadata from those images, local absolute paths, machine build caches, unneeded device MAC/USB identifiers, serial session logs and earlier experimental firmware bundles are not part of this publication.

Current English documents summarize established results. Dated Dutch reports are retained as historical records; not every file they mention is included. These reports are not current manufacturer specifications.

## External material

Espressif libraries, Arduino tools, NumPy, patents, manufacturer pages and linked third-party projects keep their own licenses/rights. No copied vendor datasheets, SDK/Arduino packages, original-controller firmware dump or third-party project source is bundled. The MIT notice does not relicense them. Product names identify the tested device; no affiliation or endorsement is claimed.

## Publishing this folder

The folder is ready for review and upload to a repository you create. No GitHub repository has been created and nothing has been pushed by preparing it. You can upload this folder's contents, or initialize Git here and use your chosen remote.

Before a public release, read the front-page scope/limitations and retain the license/provenance notices. You do not need to publish the larger private workspace. Compiled firmware may be attached to a later GitHub Release after rebuilding and verifying its board settings; this source package does not bundle compiled SDK components.
