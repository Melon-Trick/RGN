from pathlib import Path
import collections,hashlib,json,shutil,subprocess
ROOT=Path(__file__).resolve().parents[2];OUT=Path(__file__).resolve().parent;DEST=ROOT/'test/benchmarks/reports/ground-topologies-20261016'
read=lambda p:json.loads(p.read_text(encoding='utf-8'))
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
rows=read(DEST/'results.json');pairs=read(DEST/'cross-platform.json');profiles=read(DEST/'profiles.json')
assert len(rows)==144 and all(r['safety_passed'] for r in rows)
assert all(sum(r['passed'] for r in rows if r['platform']==p)==48 for p in ('Windows','Linux'))
receipt=next((OUT/'windows-qualification').glob('*/regression.json'));development=read(receipt)
assert development['passed']
pilot=read(OUT/'pilot/summary.json');assert len(pilot)==18 and sum(r['passed'] for r in pilot)==15
recordings=[]
for p in list((OUT/'profiles').glob('*/perf.data'))+list((OUT/'profiles-rejected').glob('*/perf.data')):
 recordings.append({'path':str(p.relative_to(ROOT)).replace('\\','/'),'bytes':p.stat().st_size,'sha256':sha(p)})
(DEST/'profile-recordings.json').write_text(json.dumps(recordings,indent=2)+'\n',encoding='utf-8')
shutil.copy2(OUT/'images/flames-overview.png',DEST/'flames-overview.png')
shutil.copy2(receipt,DEST/'development.json')
shutil.copy2(OUT/'images/attribution.json',DEST/'attribution.json')
exe=ROOT/'build/Windows/editor/tools/editor/rgn.editor-report.exe'
previous=read(ROOT/'test/benchmarks/reports/ground-sphere-smoothing-20261016/runners.json')
assert sha(exe)==previous['windows']['sha256']
runners={'Windows':{'path':str(exe.relative_to(ROOT)).replace('\\','/'),'sha256':sha(exe)},'Linux':read(OUT/'linux/identity.json'),'previous_runners':previous}
(DEST/'runners.json').write_text(json.dumps(runners,indent=2)+'\n',encoding='utf-8')
sources=['tools/editor/CMakeLists.txt','tools/editor/tests/crowd_arrival_region.py','tools/editor/tests/crowd_arrival_contracts.py',
         'tools/editor/tests/crowd_matrix_contracts.py','tools/editor/tests/crowd_matrix.py','tools/editor/tests/crowd_audit.py',
         'tools/editor/tests/crowd_scenarios.py','tools/editor/tests/crowd_transform.py','tools/test/development.json',
         'tools/test/DEVELOPMENT.md','tools/visualization/render_crowd_topologies.py']
manifest={'base_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),'sources':[
 {'path':name,'canonical_lf_sha256':hashlib.sha256((ROOT/name).read_text(encoding='utf-8').replace('\r\n','\n').encode()).hexdigest()} for name in sources]}
(DEST/'source-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
table='\n'.join('| '+p+' | '+t+' | '+str(n)+' | '+str(sum(r['passed'] for r in rows if r['platform']==p and r['topology']==t and r['agents']==n))+'/18 |'
 for p in ('Windows','Linux') for t in ('doorway64','counterflow64') for n in (8,16))
cpu='\n'.join('| '+r['case']+' | '+str(r['steps'])+' | '+f"{r['cpu_period_ns']/1e6:.2f}"+' | '+f"{r['inclusive_percent']['stopping_forecast']:.2f}%"+' | '+f"{r['inclusive_percent']['support']:.2f}%"+' |' for r in profiles)
observed='\n'.join('| '+r['case']+' | '+str(r['observation_steps'])+' | '+str(r['terminal_observed'])+'/16 |' for r in profiles if 'observation_steps' in r)
text=f'''# Ground : porte et flux opposés — 16 octobre 2026

Catmull–Rom centripète explicitement choisi : **36/36 scènes à huit sphères par
plateforme**, soit **288 arrivées certifiées Windows et 288 Linux**. Le balayage
à seize reste partiel : **12/36** ; les 24 échecs par plateforme sont conservés.
Il s'agit du contrôle réactif : réservations désactivées, aucun CBS exécuté.

| Plateforme | Topologie | Sphères | Succès |
| --- | --- | ---: | ---: |
{table}

Chaque cohorte comporte trois dynamiques (originale/lente/rapide), deux poses
(identité ou quart de tour translaté) et trois ordres (direct/inverse/mélange19).
Seul le lissage3 est sélectionné ; profils, régions finales, géométrie, quotas,
seuil de progression1,25s et limite1800pas restent ceux des fixtures existantes.
Les acteurs viennent du même échantillonnage géométrique du catalogue64.
Toutes les scènes contiennent des courbes retenues ; aucun nom de fixture ou
choix de mode n'a été ajouté dans le comportement natif.

![Durée et verdict conservé](comparison.png)

Les croix indiquent la durée jusqu'au refus, jamais une arrivée. Toutes les144
scènes passent l'oracle de corps balayés, vitesses/accélérations/jerks et contrôles
de support enregistrés ; cela ne valide pas la physique dynamique d'un hôte.
Écart balayé minimum : {min(r['minimum_swept_clearance_m'] for r in rows):.12g}m.
Prévisions retenues : {max(r['peak_retained_bytes'] for r in rows)}octets au plus
sur2Mio, compteur distinct du RSS ; aucun épuisement de quota de prévision.
Les scènes réussies finissent toutes au repos dans leur région originale.

## Quatre catégories de validation

1. Matrice native :72 rapports Windows et72 Linux, dont36/36 succès à huit
   et12/36 à seize. {sum(p['facts_identical'] for p in pairs)}/72 paires de faits
   (trajectoires, arrivées, erreurs, pas) identiques ; détail des écarts dans
   [cross-platform.json](cross-platform.json). Les durées CPU sont exclues.
2. Gardes permanentes via development.py :5/5 CTest, 36 scènes positives des deux
   nouvelles topologies, les12 scènes historiques et10 contrats de l'oracle.
   Le producteur conserve six échecs historiques et douze échecs de topologies
   lorsque le reporter manque ; famille non qualifiée refusée. Même garde CLI
   Linux. Six contrats de sélection development et py_compile passent.
3. Balayage exploratoire :18 scènes Windows, modes2/3/9, deux topologies,
   populations4/8/16 ;15/18 succès, trois refus conservés. Cela ne qualifie pas
   les familles2/9 sur toute la matrice. Les observations3600pas ci-dessous
   conservent le verdict et le préfixe natifs de leurs propres exécutions Linux.
4. Quatre profils CPU Linux :499Hz, DWARF65528, faits et compteurs identiques
   à leurs propres replays non instrumentés. Aucun gain CPU revendiqué entre
   scènes effectuant des travaux différents. Le noyau/binaire n'est pas modifié.

## Coût observé et limites de progression

| Cas | Pas | CPU échantillonné ms | Prévision d'arrêt incluse | Support Ground inclus |
| --- | ---: | ---: | ---: | ---: |
{cpu}

Ces pourcentages inclusifs se recouvrent, ils ne s'additionnent pas.
Fréquence perdue/inconnue : voir les logs perf et profiles.json, sans masquer
les diagnostics. Les quatre profils retenus ont0% de symboles inconnus et
aucune perte signalée. Le premier enregistrement du flux mode2 a perdu un
bloc ; il est conservé sous Linux/profiles-rejected et exclu des mesures.
Son rejeu isolé utilise1024pages de tampon perf ; les
faits et compteurs restent identiques. Les fichiers perf.data restent sous build, avec SHA/taille
dans profile-recordings.json ; stacks complets et SVG sont retenus.

| Observation explicite sans modifier le seuil | Pas observés | Au repos dans leur région |
| --- | ---: | ---: |
{observed}

La porte étudiée conserve un acteur à5,1385547m de son but pour un rayon
d'arrivée demandé de5m ; aucun déplacement sur les75derniers intervalles,
aucun refus de corps. Les15autres sont au repos dans leurs régions. Ce cas
conserve donc un obstacle concret à l'arrivée après60s, distinct des deux
flux observés qui terminent après leur première alerte. Le rayon demandé
n'est jamais élargi pour compter ce cas comme réussi.

![Profils des quatre situations](flames-overview.png)

Les refus tardifs et les flux face à face doivent être distingués : une
prévision de freinage sûre garantit la séparation, pas un ordre de passage
global ni une arrivée avant le seuil de progression. Les observations finies
ne prouvent aucune impossibilité universelle. Ne pas augmenter les défauts,
effacer les alertes ou généraliser les succès à seize selon la seule scène
d'origine. Prochaine action :traiter la coordination des flux face à face et
l'attente terminale, avec rotations/ordres et régions originales comme gardes.
Le retour discret Hermite1, les constantes de projection KIN-001, les grands
refus de réservation Ground et la parité C/Java des topologies à huit restent
ouverts. PLAN-001 et ARCH-001 ne sont pas clos.

## Reproduction et intégrité

```powershell
python tools/test/development.py --scope editor-crowd-topologies --build build/Windows/editor --configuration Release --jobs 2
```

La campagne diagnostique ajoute --agents 16 aux deux topologies, avec
crowd_arrival_region.py --smoothing-mode 3 et les trois dynamiques.
Les arguments réels sont conservés dans les reçus et recettes de l'archive.
[native-reports.zip](native-reports.zip) contient les JSON natifs complets,
entrées, régions originales, résumés, logs et profils textuels. ZIP/BZIP2 sans perte,
CRC et relecture de l'oracle pour144 rapports contrôlés. Aucun décimateur,
décodeur spécial ou réencodage de flottants nécessaire. Extraction standard :
python -m zipfile -e native-reports.zip output. Les scènes/paramètres
ont été comparés aux générateurs avant archivage ; les SHA de chaque membre
sont dans archive-manifest.json, binaires dans runners.json.

Source de production, ABI, schéma, défauts et baseline164 inchangés. Le build
incrémental est sans travail natif ; aucun nouveau passage Java, Recast,
21benchmarks ou qualification Studio globale n'est revendiqué pour ce lot de
tests. Leurs preuves précédentes restent datées dans les rapports propriétaires.

Revue d'architecture du lot : la variation appartient à la fixture Python,
l'exécution utilise le runner natif existant et l'oracle reste indépendant.
Le nouveau paramètre de topologie compose les générateurs partagés ; aucune
implémentation d'algorithme, copie Java ou branche par scène n'est ajoutée au
natif. Les anciens appels de fixture et noms des12cas restent compatibles.
Cette revue locale ne certifie pas la conformité de tout le projet.
'''
(DEST/'README.md').write_text(text,encoding='utf-8')
shutil.copy2(OUT/'publish.py',DEST/'publish.py')
