"""Analytical geometry expectations independently validate the report's clipping consumer."""
from chord_support import xy,gaps,binary32
from pathlib import Path
import json

base=Path(__file__).resolve().parent
def prepared(triangles):
 return [([min(p[0] for p in t),min(p[1] for p in t),max(p[0] for p in t),max(p[1] for p in t)],[xy(p) for p in t]) for t in triangles]

checks=0
for scale in (.5,1,2):
 for offset in (-5000,0,5000):
  for swapped in (False,True):
   for reverse in (False,True):
    def point(x,y):
     a,b=(y,x) if swapped else (x,y)
     return [binary32(offset+scale*a),binary32(offset+scale*b),0]
    square=[[(0,0),(1,0),(1,1)],[(0,0),(1,1),(0,1)]]
    triangles=prepared([[point(*p) for p in t] for t in square])
    a,b=point(0,.5),point(1,.5)
    if reverse:a,b=b,a
    assert gaps(a,b,triangles)==[];checks+=1
    strips=triangles+prepared([[point(x+2,y) for x,y in t] for t in square])
    a,b=point(0,.5),point(3,.5)
    if reverse:a,b=b,a
    holes=gaps(a,b,strips);assert len(holes)==1 and holes[0]['xy_length']==scale;checks+=1
    # Duplicate and reversed triangle order cannot fill or enlarge the known middle hole.
    assert gaps(a,b,list(reversed(strips))+strips)==holes;checks+=1
tri=prepared([[[0,0,0],[1,0,0],[0,1,0]]])
assert gaps([0,0,0],[1,0,0],tri)==[];checks+=1
assert len(gaps([-1,0,0],[0,0,0],tri))==1;checks+=1
degenerate=prepared([[[0,0,0],[1,0,0],[2,0,0]]])
assert gaps([0,0,0],[1,0,0],degenerate)[0]['xy_length']==1;checks+=1
assert xy([22.2000008,0,0])[0]!=__import__('fractions').Fraction(22.2000008);checks+=1
assert xy([22.2000008,0,0])[0]==__import__('fractions').Fraction(binary32(22.2000008));checks+=1
assert checks==113
print('oracle_checks',checks,'passed')
