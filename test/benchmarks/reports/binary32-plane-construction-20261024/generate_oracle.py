"""Independent exact-rational RNE oracle over binary32 inputs; test tooling only."""
from fractions import Fraction
from pathlib import Path
import json
import random
import struct
import sys

base=Path(__file__).resolve().parent
decode=lambda bits:struct.unpack('<f',struct.pack('<I',bits))[0]
encode=lambda value:struct.unpack('<I',struct.pack('<f',value))[0]

def rounded(x):
    if not x:return 0
    sign=0x80000000 if x<0 else 0
    x=abs(x); n=x.numerator;d=x.denominator
    exponent=n.bit_length()-d.bit_length()
    if x < (Fraction(2)**exponent):exponent-=1
    unit=max(exponent-23,-149)
    if unit<0:n<<=-unit
    else:d<<=unit
    q,r=divmod(n,d)
    if 2*r>d or (2*r==d and q&1):q+=1
    if q==0:return sign
    if q >= 1<<24:q>>=1;unit+=1
    if q < 1<<23:return sign|q
    return sign|((unit+23+127)<<23)|(q-(1<<23))

def expected(a,b,x,y,p):
    if p==a or x==y:return encode(x)
    if p==b:return encode(y)
    a,b,x,y,p=map(Fraction,(a,b,x,y,p))
    return rounded((y*a-x*b+p*(x-y))/(a-b))

rng=random.Random(0x52474e)
def finite():
    while True:
        b=rng.getrandbits(32)
        if b&0x7f800000!=0x7f800000:return decode(b)
rows=[]
for _ in range(12000):
    a,p,b=sorted((finite(),finite(),finite()))
    if a==b:continue
    if rng.randrange(2):a,b=b,a
    x,y=finite(),finite()
    rows.append([*map(encode,(a,b,x,y,p)),expected(a,b,x,y,p)])
for extent in (1.,1e8,1e10,1e20,decode(0x7f7fffff)):
    extent=decode(encode(extent))
    for p in (-1.,0.,1.):
        if abs(p)>extent:continue
        for a,b,x,y in ((-extent,extent,-extent,extent),(-extent,extent,extent,-extent),(-extent,extent,1.,1.)):
            rows.append([*map(encode,(a,b,x,y,p)),expected(a,b,x,y,p)])
for a,b,x,y,p in (
    (-1.,1.,-decode(1),0.,decode(0x3f7fffff)),
    (-1.,1.,0.,decode(1),decode(0xbf7fffff)),
    (-1.,1.,-decode(1),decode(1),0.),
    (0.,1.,1.,decode(0x3f800001),.5),
    (0.,1.,decode(0x3f800001),decode(0x3f800002),.5),
    (0.,1.,-1.,-decode(0x3f800001),.5),
    (0.,1.,-decode(0x3f800001),-decode(0x3f800002),.5),
    (-decode(0x7f7fffff),decode(0x7f7fffff),-decode(0x7f7fffff),decode(0x7f7fffff),decode(1)),
):
    rows.append([*map(encode,(a,b,x,y,p)),expected(a,b,x,y,p)])
path=Path(sys.argv[1]) if len(sys.argv)>1 else base/'rational-oracle.csv'
path.write_bytes(('\n'.join(','.join(map(str,row)) for row in rows)+'\n').encode())
print('Generated',len(rows),'independent exact-rational cases',flush=True)
