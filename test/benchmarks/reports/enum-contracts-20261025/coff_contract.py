"""Resolve section/symbol indexes before comparing these x86_64 COFF objects."""
import hashlib
import struct

def normalized(data):
    machine,count,_,offset,total,optional,_=struct.unpack_from('<HHIIIHH',data)
    assert machine==0x8664 and optional==0
    pool=data[offset+18*total:]
    def long_name(value):
        return pool[value:].split(b'\0')[0].decode()
    sections=[]
    for index in range(count):
        position=20+40*index
        short=data[position:position+8].rstrip(b'\0').decode()
        name=long_name(int(short[1:])) if short.startswith('/') else short
        size,pointer,relocs=struct.unpack_from('<III',data,position+16)
        n=struct.unpack_from('<H',data,position+32)[0]
        flags=struct.unpack_from('<I',data,position+36)[0]
        sections.append(dict(name=name,bytes=size,data_sha256=hashlib.sha256(data[pointer:pointer+size]).hexdigest(),
                             relocations_offset=relocs,relocations_count=n,flags=flags))
    symbols={}
    index=0
    while index<total:
        position=offset+18*index
        raw=data[position:position+8]
        name=long_name(struct.unpack_from('<I',raw,4)[0]) if raw[:4]==b'\0'*4 else raw.rstrip(b'\0').decode()
        value,section,kind,storage,aux=struct.unpack_from('<IhHBB',data,position+8)
        assert storage!=105,'Weak external fallback requires a separate normalizer'
        symbols[index]=dict(name=name,value=value,section=sections[section-1]['name'] if section>0 else section,
                            type=kind,storage=storage)
        index+=1+aux
    for section in sections:
        start=section.pop('relocations_offset')
        n=section.pop('relocations_count')
        relocations=[]
        for index in range(n):
            address,symbol,kind=struct.unpack_from('<IIH',data,start+10*index)
            relocations.append(dict(offset=address,kind=kind,symbol=symbols[symbol]))
        section['relocations']=relocations
    return sorted(sections,key=lambda s:s['name'])
