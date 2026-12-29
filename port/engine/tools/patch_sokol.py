#!/usr/bin/env python3
"""patch_sokol.py : our changes to third_party/sokol/sokol_gfx.h: ASTC 8x8 textures (the packed textures of the mobile profile), and GL instance step rates over 127. Run again after updating sokol."""
# (by hand, not in this script: SOKOL_MTL_RPS in _sg_mtl_create_pipeline: a pipeline made aside, platform_apple.mm)
# (by hand, not in this script: SG_GL_PROGRAM in _sg_gl_create_shader: a program compiled aside by platform_web.cpp is taken as it is)
import os, re
p = os.path.dirname(os.path.abspath(__file__)) + '/../third_party/sokol/sokol_gfx.h'; s = open(p).read()
def six(s):   # ASTC 6x6 beside every 8x8 (engine/src/materials.inl)
    if 'ASTC_6x6_RGBA' in s: raise SystemExit('already patched')
    s = re.sub(r'(?m)^([^\n]*ASTC_8x8_RGBA[^\n{]*)\n(?!\s*return 0x93B7)', lambda m: m[0] + m[1].replace('8x8', '6x6').replace('0x93B7', '0x93B4') + '\n', s)
    s = s.replace('        case SG_PIXELFORMAT_ASTC_8x8_RGBA:\n            return 0x93B7;', '        case SG_PIXELFORMAT_ASTC_6x6_RGBA:\n            return 0x93B4;\n        case SG_PIXELFORMAT_ASTC_8x8_RGBA:\n            return 0x93B7;')
    return s.replace('    if (fmt == SG_PIXELFORMAT_ASTC_8x8_RGBA) {\n        return 8;', '    if (fmt == SG_PIXELFORMAT_ASTC_8x8_RGBA) {\n        return 8;\n    } else if (fmt == SG_PIXELFORMAT_ASTC_6x6_RGBA) {\n        return 6;')
if 'ASTC_8x8_RGBA' in s: open(p, 'w').write(six(s)); raise SystemExit('6x6 added')
def sub(a, b, n=1):
    global s
    assert s.count(a) >= n, a; s = s.replace(a, b)
sub('    SG_PIXELFORMAT_ASTC_4x4_SRGBA,\n', '    SG_PIXELFORMAT_ASTC_4x4_SRGBA,\n    SG_PIXELFORMAT_ASTC_8x8_RGBA,   // (cityride)\n')
sub('        case SG_PIXELFORMAT_ASTC_4x4_SRGBA:\n            return true;', '        case SG_PIXELFORMAT_ASTC_4x4_SRGBA:\n        case SG_PIXELFORMAT_ASTC_8x8_RGBA:\n            return true;')
sub('        case SG_PIXELFORMAT_ASTC_4x4_SRGBA:\n            return 16;', '        case SG_PIXELFORMAT_ASTC_4x4_SRGBA:\n        case SG_PIXELFORMAT_ASTC_8x8_RGBA:\n            return 16;')
sub('    if (_sg_is_compressed_pixel_format(fmt)) {\n        return 4;', '    if (fmt == SG_PIXELFORMAT_ASTC_8x8_RGBA) {\n        return 8;\n    } else if (_sg_is_compressed_pixel_format(fmt)) {\n        return 4;')
sub('            return GL_COMPRESSED_RGBA_ASTC_4x4_KHR;\n', '            return GL_COMPRESSED_RGBA_ASTC_4x4_KHR;\n        case SG_PIXELFORMAT_ASTC_8x8_RGBA:\n            return 0x93B7;  // GL_COMPRESSED_RGBA_ASTC_8x8_KHR\n')
sub('        case SG_PIXELFORMAT_ASTC_4x4_RGBA:      return GL_COMPRESSED_RGBA_ASTC_4x4_KHR;\n', '        case SG_PIXELFORMAT_ASTC_4x4_RGBA:      return GL_COMPRESSED_RGBA_ASTC_4x4_KHR;\n        case SG_PIXELFORMAT_ASTC_8x8_RGBA:      return 0x93B7;\n')
sub('        case SG_PIXELFORMAT_ASTC_4x4_RGBA:          return MTLPixelFormatASTC_4x4_LDR;\n', '        case SG_PIXELFORMAT_ASTC_4x4_RGBA:          return MTLPixelFormatASTC_4x4_LDR;\n        case SG_PIXELFORMAT_ASTC_8x8_RGBA:          return MTLPixelFormatASTC_8x8_LDR;\n')
s, n = re.subn(r'( *)_sg_pixelformat_sf\(&_sg\.formats\[SG_PIXELFORMAT_ASTC_4x4_SRGBA\]\);\n', lambda m: m[0] + m[1] + '_sg_pixelformat_sf(&_sg.formats[SG_PIXELFORMAT_ASTC_8x8_RGBA]);\n', s); assert n >= 2
# Apple Silicon Macs read ASTC too (sokol has it for iOS alone)
sub('        _sg_pixelformat_sf(&_sg.formats[SG_PIXELFORMAT_BC7_SRGBA]);\n    #else\n', '        _sg_pixelformat_sf(&_sg.formats[SG_PIXELFORMAT_BC7_SRGBA]);\n        if ([_sg.mtl.device supportsFamily:MTLGPUFamilyApple7]) {   // (cityride)\n            _sg_pixelformat_sf(&_sg.formats[SG_PIXELFORMAT_ASTC_4x4_RGBA]);\n            _sg_pixelformat_sf(&_sg.formats[SG_PIXELFORMAT_ASTC_4x4_SRGBA]);\n            _sg_pixelformat_sf(&_sg.formats[SG_PIXELFORMAT_ASTC_8x8_RGBA]);\n        }\n    #else\n')
i = s.index('return MTLPixelFormatBC7_RGBAUnorm_sRGB;\n') + len('return MTLPixelFormatBC7_RGBAUnorm_sRGB;\n')
s = s[:i] + '        case SG_PIXELFORMAT_ASTC_4x4_RGBA:          return MTLPixelFormatASTC_4x4_LDR;   // (cityride)\n        case SG_PIXELFORMAT_ASTC_4x4_SRGBA:         return MTLPixelFormatASTC_4x4_sRGB;\n        case SG_PIXELFORMAT_ASTC_8x8_RGBA:          return MTLPixelFormatASTC_8x8_LDR;\n' + s[i:]
sub('    int8_t divisor;         // -1', '    int divisor;            // (cityride: was int8_t, a large step_rate wrapped to 0) -1')
sub('        [_sg.mtl.cmd_buffer presentDrawable:_sg.mtl.cur_drawable];\n', '        #ifdef SOKOL_MTL_PRESENT\n        SOKOL_MTL_PRESENT(_sg.mtl.cmd_buffer, _sg.mtl.cur_drawable);   // (cityride: an even pace under a frame cap)\n        #else\n        [_sg.mtl.cmd_buffer presentDrawable:_sg.mtl.cur_drawable];\n        #endif\n')
sub('gl_attr->divisor = (int8_t) step_rate;', 'gl_attr->divisor = step_rate;')
open(p, 'w').write(six(s)); print('patched')
