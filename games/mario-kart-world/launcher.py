#!/usr/bin/env python3
# Usage: launcher.py <nxnative folder> <rewritten modules dir> <out.json>
# The app and switch2mac.py run use the same list. Only env.txt keys are fixed in the app.
import json, os, sys
from pathlib import Path

repo, patched, out = sys.argv[1:4]
sys.path[:0] = [os.path.join(repo, 'dm/games'), os.path.join(repo, 'dm/tools')]
os.environ.update(SETTINGS_PLATFORM='mac', GFXAPI='nvn', DM_LANG='en-US')
import nacp, settings
nacp.languages = lambda control: ['en-US']  # This dump has no control.nacp.
d = settings.build('0400C3F00006E000', patched, None)
rows = {s['env']: s for s in d['settings']}


def toggle(env, label, note, *, on='1', off='0', section='Performance'):
    row = dict(env=env, kind='toggle', section=section, label=label + ' (recommended)',
               note=note, default=on, on=on, off=off)
    return row


def recommend_choice(row):
    for option in row['options']:
        if option[0] == row['default']:
            option[1] += ' (recommended)'
    return row


overlay = dict(env='DM_OVERLAY', kind='choice', section='Game', label='Performance overlay',
               note='Press 1 to cycle between compact, detailed and off.',
               default='compact', level='basic', options=[['compact', 'Compact'], ['detailed', 'Detailed'], ['off', 'Off']])
rows['DM_FULLSCREEN']['default'] = '1'
recommend_choice(rows['DM_FULLSCREEN'])
recommend_choice(rows['DM_PRESENT_UPSCALE'])
display = [
    recommend_choice(dict(env='DM_FULLSCREEN_STYLE', kind='choice', section='Game', label='Fullscreen style',
                          note='Auto uses a borderless window on variable refresh rate displays and native fullscreen on fixed-rate displays.',
                          default='auto', options=[['auto', 'Auto'], ['native', 'Native'], ['borderless', 'Borderless']])),
    toggle('DM_PRESENT_LATENCY_BY_SCREEN', 'Adaptive frame latency',
           'Reduces input delay on fixed-rate displays in native fullscreen.', section='Game'),
]

# The reflection-filter keys are for 1.0.0 and 1.8.0 respectively. Keep the unsafe store
# optimization disabled in env.txt. It leaves karts transparent on the title screen.
performance_mode = toggle('DM_NVN_SKIP_FS', 'Performance mode', 'Skips one reflection update. Turn off for full reflections.',
           on='83ea368cd702b9de,b655102c70882fe9', off='none')
performance = [
    toggle('DM_NVN_NX2_SCENERY', 'Stable vegetation', 'Keeps trees and plants visible as the camera moves.'),
    toggle('DM_NVN_NX2_RANGE_SIZE', 'Scenery placement', 'Prevents different objects from sharing a draw slot.'),
    toggle('DM_NVN_TBDR', 'Fast render passes', 'Combines GPU work to improve split-screen frame rates.'),
    toggle('DM_NVN_ENC_THREAD', 'Encode thread', 'Prepares Metal commands on a separate thread.'),
    toggle('DM_NVN_SDX_CACHE', 'Cache shader bindings', 'Reuses the list of texture slots for each program.'),
    toggle('DM_NVN_CBUF_CACHE', 'Cache buffer addresses', 'Reuses address translations while the memory pool stays valid.'),
    toggle('DM_MEM_MAP_LIMIT', 'Game memory budget', 'Counts mapped pages toward the game’s memory limit.'),
    recommend_choice(dict(env='DM_NVN_PKG_EVICT', kind='choice', section='Performance', label='Release idle textures',
                          note='Reloads texture copies on demand. A shorter delay saves memory.',
                          default='4', options=[['4', '4 seconds'], ['60', '60 seconds'], ['0', 'Off']])),
    toggle('DM_NVN_PKG_WALL', 'Use elapsed time', 'Keeps the texture release delay consistent when frame rates drop. Off counts 60 frames per second.'),
    toggle('DM_SPARSE_CHUNK_MB', 'Smaller texture heaps', 'Limits each allocation step to 8 MiB to reduce unused memory.', on='8'),
    toggle('DM_SPARSE_DRAIN', 'Reclaim retired textures', 'Checks for unused graphics memory even when uploads stop.'),
    toggle('DM_SPARSE_RT', 'Sparse render targets', 'Keeps large render targets tiled to save memory. Turn off if ground or water looks wrong.'),
]

controls = [
    toggle('DM_PAD_HOLD', 'Keep players connected', 'Keeps a player in the race if their controller disconnects.', section='Controls'),
    toggle('DM_PAD_COMPACT', 'Reuse player slots', 'Gives a replacement controller the lowest available player number.', section='Controls'),
]
rows['DM_RUMBLE']['label'] = 'Game rumble (recommended)'
rows['DM_RUMBLE_GAIN']['note'] = '300% (recommended). Set to 100% for the original strength.'
rows['DM_RUMBLE_FLOOR']['note'] = '25% (recommended) makes quiet effects easier to feel on Xbox and similar controllers. Zero disables the minimum. Split Joy-Con halves use their own rumble.'

# The two Mac interfaces share the same order and disclosure groups.
testing = [
    dict(env='DM_NVN_MEM_LIFE', label='Log graphics memory', kind='toggle', default='0', on='1', off='0',
         note='Record texture memory and delayed releases in the game log.'),
    dict(env='DM_FOCUS_IGNORE', label='Keep playing in the background', kind='toggle', default='0', on='1', off='0',
         note='Keep menus active when another app has focus during automated tests.'),
    dict(env='DM_TEST_PLAYERS', label='Scripted players', kind='choice', default='0',
         options=[['0', 'Off'], ['2', '2 players'], ['3', '3 players'], ['4', '4 players']],
         note='Reserve controller slots after player 1 for scripted input. This does not start a race.'),
]

play = [rows['DM_FULLSCREEN'], overlay, performance_mode]
pads = [rows[k] for k in ('DM_JOYCON_SPLIT', 'DM_RUMBLE', 'DM_RUMBLE_GAIN')]
other = [s for s in d['settings'] if s not in play + pads and s['env'] not in ('DM_METAL_HUD', 'DM_NVN_ENC_THREAD')]
advanced = display + [s for s in other if s['section'] != 'Controls'] + performance
pad_options = [s for s in other if s['section'] == 'Controls'] + controls

d['settings'] = []
for section, level, group in [('Play', 'basic', play), ('Play', 'advanced', advanced),
                              ('Play', 'testing', testing), ('Controls', 'basic', pads),
                              ('Controls', 'advanced', pad_options)]:
    for row in group:
        d['settings'].append(dict(row, section=section, level=level))
Path(out).write_text(json.dumps(d, indent=1, ensure_ascii=False) + '\n', encoding='utf-8')
print(out, len(d['settings']), 'settings')
