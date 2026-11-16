#!/usr/bin/env python3
"""Writes the recompiler config of a Dead or Alive 3 release (XDK builds the SDK has no signatures for).

    python tools/make_config.py <us|eu> <XbSymbolDatabase CLI output> [--out config/<name>.toml]

Function addresses come from the XbSymbolDatabase CLI scan of the release's default.xbe (names after the "LIB__"
prefix are the SDK's names where both have the function). The rest is listed below, each address proven by the code it
names. Names the SDK binds to that the image lacks are written as 0 and become trapping stubs.
"""
import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

HEADER = '''# Recompiler input for default.xbe (Dead or Alive 3, {release}), written by tools/make_config.py

[xbe]
path = "{assets}/default.xbe"
title = 0x{title:08X}
entry = 0x{entry:X}
xdk = {xdk}
out = "generated/{out}"
partitions = 32
code_sections = [".text", "D3D", "D3DX", "XGRPH", "DSOUND", "PSGSFD00", "PSGSFD_I", "PSGSFD_B", "PSGSFD_P", "XPP"]

# extra entry points
[functions]
'''

# entry points the host implements for these older libraries: XAPI fibers (sdk/runtime/xdk/fibers.cpp) and the D3D8
# functions with their older signatures (sdk/runtime/xdk/d3d8.cpp)
OLDER = ['ConvertThreadToFiber', 'CreateFiber', 'DeleteFiber', 'SwitchToFiber',
         'D3DDevice_Reset', 'D3DDevice_GetBackBuffer', 'D3DDevice_GetRenderTarget', 'D3DDevice_GetDepthStencilSurface',
         'D3DDevice_SetVertexShaderConstant']

GAMES = {
    # USA: XAPI 3911, D3D8 3925, DSOUND 3936
    'us': dict(
        release='USA', assets='assets', title=0x54430001, entry=0x1651A5, xdk=3925, out='game', config='game.toml',
        older=OLDER[:5] + ['D3DDevice_GetBackBuffer', 'D3DDevice_GetRenderTarget', 'D3DDevice_GetDepthStencilSurface',
                           'D3DDevice_Present', 'D3DDevice_SetVertexShaderConstant'],
        # functions XbSymbolDatabase does not name, or names differently
        extra={
            'D3D_InternalAddRef': 0x1B4960,           # SetTexture 0x1B1E70 and SetIndices 0x1B1EB1 call it, adds 0x80000
            'D3D_InternalRelease': 0x1B4A60,          # subtracts 0x80000, D3D_DestroyResource when nothing holds it
            'D3DDevice_MakeSpace': 0x1B8B00,          # CDevice_MakeSpace, thiscall on the device, returns the push pointer
            'D3D_InitDefaultState': 0x1B8F70,         # identity transforms, default render and texture stage states, no arguments
            '_CIacos': 0x18E9D8, '_CIasin': 0x18F1C8,  # found by the SDK's 5849 signatures (same CRT bytes)
            'crt_acos': 0x18E9F5, 'crt_asin': 0x18F1E5, 'crt_pow': 0x18DC84, 'crt_tan': 0x18ED7D,
        },
        data={
            'D3D_Device': 0x1C0800,                   # Direct3D_CreateDevice 0x1B4F00 stores it in D3D__pDevice
            'D3D_pDevice': 0x1C3390,
            'D3D_DirtyFlags': 0x1C0808,               # the device's dirty flags, SetTexture 0x1B1D32, SetRenderStateNotInline 0x1B2415
            'D3D_IndexData': 0x1C017C,                # D3DDevice_SetIndices 0x1B1EB9
            'D3D_DeferredTextureState': 0x1C0180,     # D3DDevice_SetTextureStageStateNotInline 0x1B2B14
            'D3D_RenderState': 0x1C0380,              # D3DDevice_SetRenderStateNotInline 0x1B23FD
            'D3D_SimpleRenderStateEncode': 0x1ED338,  # D3DDevice_SetRenderStateNotInline 0x1B23EA
            'D3D_Streams': 0x1C05C8,                  # D3DDevice_SetStreamSource 0x1B42AA
            'XPP_GamepadType': 0x1E59E0,              # XbSymbolDatabase g_DeviceType_Gamepad
            'XPP_MemoryUnitType': 0x1E5960,           # XbSymbolDatabase g_DeviceType_MU
            'DSound_StreamVtable': 0,                 # the image has no DirectSound streams
            'DSound_StreamVtable2': 0,
        }),
    # Europe: every library 4134
    'eu': dict(
        release='Europe', assets='assets_eu', title=0x4D53002D, entry=0x18D4F9, xdk=4134, out='game_eu',
        config='game_eu.toml', older=OLDER,
        extra={
            'D3D_InternalAddRef': 0x1E1170,           # adds 0x80000 to a resource's count (inlined in SetTexture 0x1DE047)
            'D3D_InternalRelease': 0x1E1270,          # subtracts 0x80000, D3D_DestroyResource 0x1E1090 when nothing holds it
            'D3D_InitDefaultState': 0x1E3820,         # identity transforms (SetTransform 0x1DCD30 ten times), default states
            '_CIacos': 0x1B943C, '_CIasin': 0x1CAE80,  # found by the SDK's 5849 signatures (same CRT bytes)
            'crt_acos': 0x1B9459, 'crt_asin': 0x1CAE9D, 'crt_pow': 0x1B8A3C, 'crt_sqrt': 0x1B8975, 'crt_tan': 0x1B850D,
        },
        data={
            'D3D_Device': 0x1EBCE0,                   # Direct3D_CreateDevice 0x1E1F40 stores it in D3D__pDevice
            'D3D_pDevice': 0x1EE7C0,
            'D3D_DirtyFlags': 0x1EB6A8,               # D3DDevice_SetTexture 0x1DE03B, D3DDevice_SetRenderStateNotInline 0x1DE855
            'D3D_IndexData': 0x1EB6A4,                # D3DDevice_SetIndices 0x1DE1D9
            'D3D_DeferredTextureState': 0x1EB6B0,     # D3DDevice_SetTextureStageStateNotInline 0x1DF15C
            'D3D_RenderState': 0x1EB8B0,              # D3DDevice_SetRenderStateNotInline 0x1DE83D
            'D3D_SimpleRenderStateEncode': 0x251760,  # D3DDevice_SetRenderStateNotInline 0x1DE82A
            'D3D_Streams': 0x1EBAF8,                  # D3DDevice_SetStreamSource 0x1E08E0
            'XPP_GamepadType': 0x211140,              # XbSymbolDatabase g_DeviceType_Gamepad
            'XPP_MemoryUnitType': 0x2110C0,           # XbSymbolDatabase g_DeviceType_MU
            'DSound_StreamVtable': 0,                 # the image has no DirectSound streams
            'DSound_StreamVtable2': 0,
        }),
    # DOA3++ (a mod of the Japanese release's executable, built six days before the European one with the same 4134
    # libraries): the European release's addresses, found again at the same place in the same library code
    'pp': dict(
        release='DOA3++', assets='assets_pp', title=0x54430000, entry=0x18CB89, xdk=4134, out='game_pp',
        config='game_pp.toml', older=OLDER,
        extra={
            'D3D_InternalAddRef': 0x1E0830,
            'D3D_InternalRelease': 0x1E0930,
            'D3D_InitDefaultState': 0x1E2EE0,
            '_CIacos': 0x1B8ACC, '_CIasin': 0x1CA540,
            'crt_acos': 0x1B8AE9, 'crt_asin': 0x1CA55D, 'crt_pow': 0x1B80CC, 'crt_sqrt': 0x1B8005, 'crt_tan': 0x1B7B9D,
        },
        data={
            'D3D_Device': 0x1EB3A0,
            'D3D_pDevice': 0x1EDE80,
            'D3D_DirtyFlags': 0x1EAD68,
            'D3D_IndexData': 0x1EAD64,
            'D3D_DeferredTextureState': 0x1EAD70,
            'D3D_RenderState': 0x1EAF70,
            'D3D_SimpleRenderStateEncode': 0x250D80,
            'D3D_Streams': 0x1EB1B8,
            'XPP_GamepadType': 0x210800,
            'XPP_MemoryUnitType': 0x210780,
            'DSound_StreamVtable': 0,
            'DSound_StreamVtable2': 0,
        }),
}


def sdk_names():
    """every function name the SDK binds to, from the 5849 signatures"""
    names, sect = [], None
    for line in open(ROOT / 'sdk/xdk/5849/signatures.toml', encoding='utf-8'):
        if line.startswith('['):
            sect = line.strip()
        elif sect == '[symbols]' and '=' in line:
            names.append(line.split('=', 1)[0].strip())
    return names


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('game', choices=sorted(GAMES))
    ap.add_argument('scan')
    ap.add_argument('--out')
    args = ap.parse_args()
    game = GAMES[args.game]
    out = Path(args.out) if args.out else ROOT / 'config' / game['config']
    db = {}
    for line in open(args.scan, encoding='utf-8', errors='replace'):
        m = re.match(r'(\w+?)__(\w+) = (0x[0-9a-fA-F]+)', line)
        if m and not m.group(2).endswith('_OFFSET'):
            db[m.group(2)] = int(m.group(3), 16)
    symbols = {}
    for n in sdk_names() + game['older']:
        symbols[n] = game['extra'].get(n, db.get(n, 0))
    width = max(map(len, symbols)) + 1
    s = HEADER.format(**game)
    s += '\n# functions the host replaces or calls by name, 0 where the image has none\n[symbols]\n'
    s += ''.join(f'{n:<{width}}= 0x{v:X}\n' if v else f'{n:<{width}}= 0\n' for n, v in symbols.items())
    s += '\n[data]\n' + ''.join(f'{n:<{width}}= 0x{v:X}\n' for n, v in game['data'].items())
    out.write_text(s, encoding='utf-8', newline='\n')
    found = sum(1 for v in symbols.values() if v)
    print(f'{out}: {found} of {len(symbols)} functions, {len(game["data"])} data')


if __name__ == '__main__':
    main()
