"""Build a metadata-only mirror catalogue from a local Steam 421810 SDF.
Pass an absolute path to the input and an absolute output .inc. No bytecode is exported.
"""
from pathlib import Path
import hashlib
import mmap
import struct
import sys


def catalogue(data):
    def unpack(fmt, pos):
        return struct.unpack_from('<' + fmt, data, pos)

    if unpack('5I', 0)[:2] != (0x20464453, 8) or unpack('2I', 12) != (45887, 10425):
        raise ValueError('expected World 421810 SDF')
    pointers, table, modules = unpack('3Q', 56)
    strings, = unpack('Q', 120)
    if (pointers, table, modules, strings) != (128, 533104, 2001488, 245306728):
        raise ValueError('unrecognized tables')

    def name(ptr):
        start = strings + ptr
        return data[start:start + 384].split(b'\0')[0].decode('utf8')

    def registers(index):
        row = modules + 80 * index
        ids, slots = unpack('QQ', row + 32)
        count = (slots - ids) // 2
        if not 0 < count < 128:
            raise ValueError('invalid register table')
        for i, r in enumerate(unpack(str(count) + 'H', ids)):
            if r >= 1075:
                raise ValueError('invalid resource')
            desc, = unpack('Q', pointers + r * 8)
            ptr, kind, key, size = unpack('QIII', desc)
            yield kind, data[slots + i], name(ptr).removesuffix('__disclosure'), (key & 0xfffff) << 12, size

    def code(index):
        offset, size = unpack('QI', modules + index * 80 + 16)
        buf = data[offset:offset + size]
        if not 0 < size <= 262144 or len(buf) != size or buf[:4] != b'DXBC':
            raise ValueError('invalid module')
        return offset, buf

    def signature(index, tag):
        _, buf = code(index)
        ptr = buf.index(tag) + 8
        count, = struct.unpack_from('<I', buf, ptr)
        for i in range(count):
            addr, num, _, typ, reg, mask = struct.unpack_from('<IIIIIB', buf, ptr + 8 + 24*i)
            label = buf[ptr+addr:ptr+addr+48].split(b'\0')[0]
            if label != b'SV_VertexID':
                yield label, num, typ, reg, mask

    # Symbols select mirror-owned constant buffers. Terrain and vegetation
    # keep their surface program with a skinned vertex interface below.
    cb = dict(CBViewProjection='V', CBScreen='S', CBRenderFrame='T', CBModel='M',
              CBROPTest='R', CBMhMaterialGlobal='G', CBLight='L', CBLightParameters='P',
              CBFog='F', CBMaterialCommon='C', CBLightProbes='B',
              CBUpdateBufferFromMeshData='Z', CBMhMaterialEMGlobal='Z')
    system = {'tSpotProjection', 'tPrimaryProjection', 'tBroadAreaShadowMap',
              'tFogVolumeMap', 'tFogTable', 'tMipFogMain', 'tMipFogTarget',
              'tMipFogTable', 'tGBuffer1', 'tSceneEnvMap'}
    # Low 12 bits are not used by an MRL3 binding. Encode default views there.
    specials = {'tShadowMap': 5, 'tVolumeBlendDepthMap': 6, 'tRefractionMap': 7}
    defaults = {'tAlbedoMap': 1, 'tOpacityMap': 1, 'tAlphaMap': 1, 'tNormalMap': 2,
                'tDetailNormalMap': 2, 'tAddNormalMap': 2, 'tFlowMap': 2, 'tRMTMap': 4,
                'tFurMap': 3, 'tPanoramaMap': 3}
    entries = {}
    for i in range(45887):
        ptr, _, key, vs, ps = unpack('QIIHH', table + i*32)
        entries[name(ptr)] = key, vs, ps
    suffix = '_General_MeshVertexShader_MeshSkin4Weight_MeshVertexInstancing_MeshInstancingDisable_MaterialPixelShaderGeneral_RenderSubScene'
    layouts = [tuple(signature(i, b'ISGN')) for i in (7141, 7143)]
    caster = tuple(signature(7141, b'OSGN'))[:6]
    records = []
    digests = {}

    def program(i):
        if i not in digests:
            pos, blob = code(i)
            digests[i] = (pos, len(blob), hashlib.sha256(blob).hexdigest())
        return list(digests).index(i)

    if hashlib.sha256(data).hexdigest() != '2abe155e990bb1f7547bda0b6a1d7f47b0ea97991506ce65dae4300e908ab00f':
        raise ValueError('catalogue generation requires the original 421810 ShaderPackage.sdf')
    # Authored material blocks can occur in either program. World-system inputs
    # are not MRL3 registers. Do not mistake their lengths for a local layout.
    cb.update(CBContactShadowInfo='Z', CBSpeedTreePrimitiveInfo='Z', CBMhMaterialVfxWave='W')
    structured = {'gJointMatrixBuffer':12, 'gJointMatrixBufferPF':12, 'gWavePointBuffer':13}
    specials.update(tSceneEnvMap=11)
    defaults.update(tFaceNormalMap=2, tNormalBlendMap=2, tDetailNormalBlendMap=2)
    def check(ok, detail):
        if not ok:
            raise ValueError(f'{family}: {detail}')

    aliases = []
    for family in sorted(n for n in entries if n.endswith('_Mt')):
        tree = family.startswith('SpeedTree')
        snow = family in ('DynamicSnow_Mt', 'SnowField_Mt')
        wave = family=='VFX_Wave_Mt'
        bridge = tree or snow or wave
        label = family + suffix
        if tree:
            label = next(n for n in entries if n.startswith(family+'_General_') and
                         n.endswith('_MeshInstancingDisable_MaterialPixelShaderGeneral_RenderSubScene'))
        key = entries[family][0]
        _, v4, ps = entries[label]
        if (v4,ps)==entries['MaterialNull'+suffix][1:]:
            aliases.append((key,family))
            continue
        flags = 0
        if bridge:
            # Input contract of the local skinned VS, linked to the original non-instanced PS.
            vr = []
            semantics = ['SV_POSITION','WorldPosition','WorldNormal','WorldTangent',
                         'WorldBiNormal','UV_Pack','VertexColor','GenericParam']
            inputs = [s for s in signature(ps,b'ISGN') if s[0]!=b'SV_IsFrontFace']
            if wave:
                semantics[1:1]=['WavePosition','OriginPosition']
                semantics[-1]='Color'
            if any(s[0]==b'VertexGI' for s in inputs):
                semantics.insert(6,'VertexGI')
                flags |= 2
            flags |= 1
            check(inputs == [(n.encode(),0,1 if n=='GenericParam' else 3,j,7 if n in ('WavePosition','OriginPosition','WorldPosition') else 15)
                             for j,n in enumerate(semantics)],'bridge PS inputs')
        else:
            _, v8, ps8 = entries[label.replace('Skin4','Skin8')]
            check(ps==ps8 and max(v4,v8,ps)<10425,'variant')
            if family in ('Standard_Chain_Mt','IvyFloor_Mt','SlantFloor_Mt'):
                for skin,orig in [('4',v4),('8',v8)]:
                    _,alt,shared = entries['Standard_Mt'+suffix.replace('Skin4','Skin'+skin)]
                    check(shared==ps and list(signature(orig,b'OSGN'))==list(signature(alt,b'OSGN')), 'standard linkage')
                v4=entries['Standard_Mt'+suffix][1]
                v8=entries['Standard_Mt'+suffix.replace('Skin4','Skin8')][1]
                flags |= 4
            check(all(tuple(signature(index,b'ISGN'))==layout for index,layout in zip([v4,v8],layouts)), 'VS layout')
            vr=list(registers(v4))
            check(vr==list(registers(v8)) and any(r[2]=='gJointMatrixBuffer' for r in vr),'VS bindings')
        pr=list(registers(ps))
        vc, pc, vt, pt = ['.'] * 12, ['.'] * 12, [0] * 12, [0] * 28
        shadow = -1
        blocks = {}
        for regs,buffers,images in [(vr,vc,vt),(pr,pc,pt)]:
            for k,j,n,h,z in regs:
                if k==3:
                    check(j<len(buffers) and buffers[j]=='.','constant slot')
                    if n in cb:
                        buffers[j]=cb[n]
                        if n=='CBContactShadowInfo':flags |= 8
                    else:
                        check(n.endswith('Local') or n in ('CBMhEmissiveFog','CBMaterialSnow','CBMhMaterialDynamicSnow'),n)
                        check(0<z<=256 and z%4==0 and blocks.setdefault(h,z*4)==z*4 and len(blocks)<=4,'local length')
                        buffers[j]='ADEX'[list(blocks).index(h)]
                elif k in (4,5):
                    check(j<len(images) and not images[j],'resource slot')
                    if k==4:
                        if n.startswith('lightProbes'):flags |= 16
                        elif n.startswith('gUpdateBuffer'):flags |= 32
                        else:
                            check(n in structured,n)
                            images[j]=structured[n]
                            if n=='gWavePointBuffer':flags |= 64
                    elif n in specials:
                        images[j]=specials[n]
                        if n=='tSceneEnvMap':flags |= 128
                    elif n not in system and n!='tContactShadowDepthMap':
                        check(z in (258,259,261,262), n)
                        images[j]=h | {258:defaults.get(n,0),259:8,261:9,262:10}[z]
                elif k==6 and n=='SSShadow':
                    check(j<16,'shadow sampler')
                    shadow=j
        if bridge:
            vc[0]='V'
            vt[0]=12
        _,_,alpha=entries.get(label.replace('_General_Mesh','_AlphaTest_Mesh').replace(
            '_General_SpeedTree','_AlphaTest_SpeedTree'),(0,0,ps))
        if alpha>=10425 or list(registers(alpha))!=pr or list(signature(alpha,b'ISGN'))!=list(signature(ps,b'ISGN')) or 7 in pt:
            alpha=ps
        casts = not bridge and 5 in pt and 7 not in pt and all(tuple(signature(i,b'OSGN'))[:6]==caster for i in (v4,v8))
        def maps(items):
            items=items[:max([i+1 for i,v in enumerate(items) if v]+[0])]
            return '{'+','.join(hex(v) if v>=4096 else str(v) for v in items)+'}'
        pair=[0,0] if bridge else [program(v4),program(v8)]
        modules_used=','.join(map(str,pair+[program(ps),program(alpha)]))
        layout=','.join(f'{{{h:#010x},{size}}}' for h,size in blocks.items())
        records.append(f'    {{{key:#010x},{{{layout}}},{len(blocks)},{flags},{{{modules_used}}},{shadow},{int(casts)},"{"".join(vc)}","{"".join(pc)}",{maps(vt)},{maps(pt)}}}, // {family}')
    if len(records)!=103 or len(aliases)!=2:
        raise ValueError('incomplete material catalogue')
    result = ['// Steam 421810. Generated by tools/mirror_catalog.py. No shader bytecode.',
              'inline constexpr Digest catalog[]={']
    result.extend(f'    {{{i},{offset},{size},"{digest}"}},' for i,(offset,size,digest) in digests.items())
    result += ['};', 'inline constexpr Family families[]={', *records, '};',
               '// Null/checkerboard and debug entries have no wearable surface shader.',
               'inline constexpr unsigned placeholders[]={']
    special=aliases+[(entries[n][0],n) for n in sorted(entries) if n.startswith('Material') and '_' not in n]
    result += [f'    {k:#010x}, // {name}' for k,name in special]+['};']
    return '\n'.join(result)+'\n'


if __name__ == '__main__':
    source, dest = map(Path, sys.argv[1:])
    if not source.is_absolute() or not dest.is_absolute() or dest.suffix != '.inc':
        raise ValueError('provide an absolute SDF and output .inc path')
    with source.open('rb') as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
        text = catalogue(data)
    dest.write_text(text, encoding='utf8', newline='\n')
