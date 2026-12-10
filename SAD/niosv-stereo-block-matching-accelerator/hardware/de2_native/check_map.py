"""Verify the generated native system, not just the source Tcl address literals."""
import argparse
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'scripts'))
from sad_profile import load_profile


def check(path, cypress=False, profiles=None, name=None):
    name = name or ('cypress' if cypress else 'isp1362')
    sad2 = name.startswith('sad2-')
    if sad2 and not cypress:
        raise ValueError('SAD2 requires Cypress')
    profile = load_profile(name, profiles)
    root = ET.parse(path).getroot()
    mod = {m.get('name'): m for m in root.findall('module')}
    def value(node, key):
        return node.findtext(f"parameter[@name='{key}']/value")
    kinds = dict(cpu='intel_niosv_m', sdram='board_sdr', sad='stereo_sad_accel', dc='isp1362_dc')
    if sad2:
        kinds.update(sad='stereo_sad_burst', fence='sad_write_fence')
    for name, kind in kinds.items():
        if mod[name].get('kind') != kind:
            raise ValueError(f'{name}: expected {kind}')
    params = {'cpu': {'resetSlave':'ram.s1','clockFrequency':'50000000'}, 'ram': {'memorySize':'65536'},
              'sad': {param: str(profile[field]) for param, field in
                      dict(N='cores', K='window', LANES='lanes', IMG_W='width', IMG_H='height').items()},
              'dc': {'CYPRESS':str(int(cypress))}}
    if sad2:
        del params['sad']['N']
    for name, fields in params.items():
        for field, expected in fields.items():
            if value(mod[name], field) != expected:
                raise ValueError(f'{name}.{field} must be {expected}')
    cpu = {'ram.s1':0, 'sdram.s1':0x08000000, 'cpu.dm_agent':0x30000}
    data = {**cpu, 'sad.csr':0x10000, 'cpu.timer_sw_agent':0x11000, 'dc.s1':0x12000}
    masters = {'cpu.instruction_manager':cpu, 'cpu.data_manager':data, 'sad.memory':{'sdram.s1':cpu['sdram.s1']}}
    if sad2:
        del masters['sad.memory']
        masters.update({'sad.rd':{'sdram.s1':0x08000000}, 'sad.wr':{'fence.s':0x08000000},
                        'fence.m':{'sdram.s1':0x08000000}})
    expected = {(m,s):address for m,slaves in masters.items() for s,address in slaves.items()}
    actual = {(c.get('start'),c.get('end')):int(value(c,'baseAddress'),0) for c in root.findall("connection[@kind='avalon']")}
    if actual != expected:
        raise ValueError(f'Unexpected native addresses/masters: {actual}')
    print(f'PASS native map: {len(actual)} Avalon connections, 50 MHz, {params["sad"]}, reset RAM and firmware offsets')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('sopcinfo', type=Path)
    parser.add_argument('--cypress', action='store_true')
    parser.add_argument('--profiles', type=Path, help='compare against a saved build configuration')
    parser.add_argument('--profile')
    args = parser.parse_args()
    check(args.sopcinfo, args.cypress, args.profiles, args.profile)
