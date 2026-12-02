#!/usr/bin/env python3
"""Capture a dense-town candidate using an isolated, emulator-only preview app.
The release app and its saved city are not changed. No store upload occurs.
"""
from pathlib import Path
import argparse
import json
import shutil
import subprocess
import tempfile
import time
import uuid

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--zoom', type=int, choices=(1, 2), default=1)
parser.add_argument('--x', type=int, default=24)
parser.add_argument('--y', type=int, default=28)
parser.add_argument('--mixed-zones', action='store_true', help='Show residential, commercial and industrial zones together with a park')
parser.add_argument('--neighborhood', action='store_true', help='Cluster developed buildings with new residential zones')
parser.add_argument('--output', default='screenshots/emery_city_full_candidate.png')
args = parser.parse_args()
if not (0 <= args.x < 48 and 0 <= args.y < 48):
    parser.error('Camera position must be inside the 48x48 map')
root = Path(__file__).resolve().parents[1]
stage = Path(tempfile.mkdtemp(prefix='pebble-tinycity-preview-'))
pebble = shutil.which('pebble') or str(Path.home() / '.local/bin/pebble')
for name in ('src', 'resources'):
    shutil.copytree(root / name, stage / name)
shutil.copy2(root / 'wscript', stage / 'wscript')
package = json.loads((root / 'package.json').read_text())
package['pebble']['uuid'] = str(uuid.uuid5(uuid.NAMESPACE_URL, 'pebble-tinycity/emulator-screenshot-preview'))
package['pebble']['displayName'] = 'TinyCity Preview'
(stage / 'package.json').write_text(json.dumps(package, indent=2) + '\n')
subprocess.run(['cc', '-std=c11', '-O2', str(root / 'tools/showcase_city.c'),
                str(root / 'src/c/sim.c'), str(root / 'src/c/assets.c'),
                '-o', str(stage / 'citygen')], check=True)
with (stage / 'src/c/showcase_city.h').open('w') as header:
    subprocess.run([str(stage / 'citygen')] + (['mixed'] if args.mixed_zones else ['neighborhood'] if args.neighborhood else []), check=True, stdout=header)
main = (stage / 'src/c/main.c').read_text()
main = main.replace('#include <pebble.h>', '#include <pebble.h>\n#include "showcase_city.h"\n_Static_assert(sizeof(showcase_city) == sizeof(TCState), "City layout mismatch");')
main = main.replace('  window_stack_push(s_window, false);', f'''  memcpy(&s_city, showcase_city, sizeof(s_city));
  s_started = true;
  s_paused = true;
  s_x = {args.x};
  s_y = {args.y};
  s_scale = {args.zoom};
  s_tool = {"TC_INDUSTRIAL" if args.mixed_zones else "TC_RESIDENTIAL" if args.neighborhood else "TC_TOOL_ROAD"};
  window_stack_push(s_window, false);''')
(stage / 'src/c/main.c').write_text(main)
subprocess.run([pebble, 'build'], cwd=stage, check=True)
subprocess.run([pebble, 'install', '--emulator', 'emery'], cwd=stage, check=True)
time.sleep(1)
output = root / args.output
output.parent.mkdir(parents=True, exist_ok=True)
subprocess.run([pebble, 'screenshot', '--no-open', '--emulator', 'emery', str(output)], cwd=stage, check=True)
print(f'Preview project: {stage}')
print(f'Candidate screenshot: {output}')
