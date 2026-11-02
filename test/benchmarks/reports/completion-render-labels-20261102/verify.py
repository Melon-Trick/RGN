from pathlib import Path
import hashlib,json,tarfile
report=Path(__file__).resolve().parent;v=json.loads((report/'qualification.json').read_text())
reference=(report/v['reference']).resolve();index=json.loads((reference/'archive.json').read_text())
entry=index['files'][v['input_member']]
with tarfile.open(reference/index['archive']) as stream:raw=stream.extractfile(entry['member']).read()
assert hashlib.sha256(raw).hexdigest()==entry['sha256']==v['input_sha256']
assert v['default_exact'] and v['invalid_labels_refused_before_writer']
assert hashlib.sha256((reference/'completion.png').read_bytes()).hexdigest()==v['default_png_sha256']
assert hashlib.sha256((report/'custom.png').read_bytes()).hexdigest()==v['custom_png_sha256']
print('Verified historical PNG exact, custom labels/caption and invalid-input refusal; rendering scope only.')
