"""Read frozen native extras; exact binary-rational XY segment support, not a body certificate."""
from pathlib import Path
from zipfile import ZipFile
from io import BytesIO
from fractions import Fraction as F
import json, math, time, struct


def binary32(v):return struct.unpack('f',struct.pack('f',float(v)))[0]
def xy(p):return tuple(F(binary32(x)) for x in p[:2])
def cross(a,b):return a[0]*b[1]-a[1]*b[0]
def sub(a,b):return (a[0]-b[0],a[1]-b[1])
def interval(a,b,t):
 area=cross(sub(t[1],t[0]),sub(t[2],t[0]))
 if not area:return None
 sign=1 if area>0 else -1
 lo,hi=F(0),F(1)
 for p,q in zip(t,t[1:]+t[:1]):
  u=sign*cross(sub(q,p),sub(a,p));v=sign*cross(sub(q,p),sub(b,p))
  delta=v-u
  if delta==0:
   if u<0:return None
  elif delta>0:lo=max(lo,-u/delta)
  else:hi=min(hi,-u/delta)
  if lo>hi:return None
 return lo,hi

def gaps(a,b,triangles):
 abox=[min(a[0],b[0]),min(a[1],b[1]),max(a[0],b[0]),max(a[1],b[1])]
 af,bf=xy(a),xy(b);spans=[]
 for box,t in triangles:
  if box[0]>abox[2] or box[2]<abox[0] or box[1]>abox[3] or box[3]<abox[1]:continue
  r=interval(af,bf,t)
  if r is not None:spans.append(r)
 cursor=F(0);result=[]
 for lo,hi in sorted(spans):
  if lo>cursor:result.append((cursor,lo))
  cursor=max(cursor,hi)
 if cursor<1:result.append((cursor,F(1)))
 return [dict(from_t=str(lo),to_t=str(hi),xy_length=float(hi-lo)*math.hypot(b[0]-a[0],b[1]-a[1]),start=[float(F(float(a[i]))+lo*(F(float(b[i]))-F(float(a[i])))) for i in range(3)],end=[float(F(float(a[i]))+hi*(F(float(b[i]))-F(float(a[i])))) for i in range(3)]) for lo,hi in result if hi>lo]
