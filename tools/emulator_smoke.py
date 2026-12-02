#!/usr/bin/env python3
"""Real-button smoke test. Starts a NEW city; overwrites the emulator's city save.
Run from the project directory after building. No physical watch is touched.
"""
from pathlib import Path
import shutil
import subprocess
import time

PEBBLE = shutil.which('pebble') or str(Path.home() / '.local/bin/pebble')
def run(*args):
    subprocess.run([PEBBLE, *args], check=True)
def click(button, count=1, duration=100):
    run('emu-button', 'click', button, '--repeat', str(count), '--interval', '600',
        '--duration', str(duration), '--emulator', 'emery')
    time.sleep(.65)
def shot(name):
    output = Path('screenshots') / name
    output.parent.mkdir(parents=True, exist_ok=True)
    run('screenshot', '--no-open', '--emulator', 'emery', str(output))
last_page, root_row, tool_row = 2, 0, 0
def select_row(old, new):
    if old != new:
        click('down' if new > old else 'up', abs(new - old))
def city_menu(row):
    global last_page, root_row
    click('back')
    if last_page != 2:
        click('back')  # remembered submenu -> city menu
    select_row(root_row, row)
    root_row = row
    click('select')
    last_page = 2

def tool(row):
    global last_page, tool_row
    city_menu(1)
    select_row(tool_row, row)
    tool_row = row
    click('select')
    last_page = 3
def move(count):
    click('down' if count>0 else 'up', abs(count))
def turn():
    click('select', duration=650)

run('install', '--emulator', 'emery')
shot('emery_title.png')
click('select'); click('select'); click('select')  # title -> new city -> River
# First district, with an adjacent connected power plant.
tool(6); click('select')  # plant at 7,7 ($3000)
turn(); move(3)           # cursor7,10
tool(3); click('select')  # residential7,10 ($100)
turn(); move(2)           # cursor9,10
tool(4); click('select')  # commercial9,10 ($100)
move(2)
tool(5); click('select')  # industrial11,10 ($100)
# Road frontage at y12, plus road/power connection on both ends.
turn(); move(2)           #11,12
turn(); move(-5)          #6,12
tool(0)
for _ in range(8):
    click('select'); move(1)
# Left vertical frontage.
move(-8); turn(); move(-2) #6,10
click('select'); move(1); click('select')
# An additional road above commercial; joins frontage via right loop later.
turn(); move(4); turn(); move(-2) #10,9
click('select')
# Save and inspect budget; leaving menus pauses time.
city_menu(2)
shot('emery_budget.png')
click('back'); click('back')
last_page = 2
# Pause for stable screenshot and verify construction state via logs.
city_menu(3)
shot('emery_city.png')
# Save & quit, then reopen and load through title menu.
city_menu(9)
time.sleep(.5)
run('install', '--emulator', 'emery')
last_page, root_row, tool_row = 2, 0, 0
click('select'); click('down'); click('select')
shot('emery_loaded.png')
# Check help and leave city paused for inspection.
city_menu(8)
shot('emery_help.png')
click('back'); click('back')
city_menu(3)
# Capture the build menu, then leave the paused city visible.
city_menu(1)
click('down', 6)
shot('emery_build.png')
click('back'); click('back')
print('Smoke test complete: construction, budget, save/quit, load, help, pause.')
