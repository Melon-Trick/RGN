from pathlib import Path
import json,sys
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
base=Path(sys.argv[1]);red=json.loads((base/'grant-old.json').read_text())
fig,ax=plt.subplots(figsize=(7,4),layout='constrained');x=[0,1]
ax.bar([v-.17 for v in x],[red['callback_failures'],red['grant_failures']],width=.34,color='#b6564a',label='Before')
ax.bar([v+.17 for v in x],[0,0],width=.34,color='#469873',label='After / both OS')
for i,value in enumerate([red['callback_failures'],red['grant_failures']]):
 ax.text(i-.17,value+1,str(value),ha='center');ax.text(i+.17,1,'0',ha='center')
ax.set_xticks(x,['Frozen settings / 72 cases','Grant and publication / 24 cases']);ax.set_ylabel('Contract failures');ax.set_ylim(0,82);ax.set_title('Streaming intent captured before geometry callbacks');ax.legend();ax.grid(axis='y',alpha=.15)
fig.savefig(base/'intent.png',dpi=150)
