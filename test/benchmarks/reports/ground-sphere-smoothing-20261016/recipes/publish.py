from pathlib import Path
import hashlib,json,shutil,subprocess
ROOT=Path(__file__).resolve().parents[2];OUT=Path(__file__).resolve().parent
DEST=ROOT/'test/benchmarks/reports/ground-sphere-smoothing-20261016';DEST.mkdir(exist_ok=True)
read=lambda p:json.loads(p.read_text(encoding='utf-8'))
rows=read(OUT/'evidence/results.json')
assert len(rows)==216 and all(r['passed'] and r['only_smoothing_changed'] for r in rows)
assert read(OUT/'final/trace-comparison.json')['bitwise_same_trails_and_arrivals']==108
assert all(r.get('passed',True) and r.get('exit',0)==0 for r in read(OUT/'final/checks.json'))
checks=OUT/'input-contracts/20261016-180442-1dc65038'
native=OUT/'windows-qualification/20261016-175103-fcfc4321'
assert read(checks/'regression.json')['passed'] and read(native/'regression.json')['passed']
assert not subprocess.check_output(['git','diff','--name-only','--','native','bindings','config'],cwd=ROOT,text=True).strip()
for path in (OUT/'evidence').iterdir():
 if path.is_file():shutil.copy2(path,DEST/path.name)
for name in ('trace-comparison.json','runners.json','checks.json','input-contracts.log'):
 shutil.copy2(OUT/'final'/name,DEST/name)
for folder,prefix in ((native,'windows-campaign'),(checks,'producer-contracts')):
 for name in ('regression.json','tests.log'):
  shutil.copy2(folder/name,DEST/(prefix+'-'+name))
shutil.copy2(OUT/'linux/commands.json',DEST/'linux-campaign.json')
for command,name in [(['python','tools/config/audit_numeric_defaults.py'],'numeric-defaults.log'),
                     (['python','tools/lint/check_ide_vcs.py'],'ide-roots.log')]:
 r=subprocess.run(command,cwd=ROOT,capture_output=True);assert r.returncode==0
 (DEST/name).write_bytes(r.stdout+r.stderr)
source_names=subprocess.check_output(['git','diff','--name-only'],cwd=ROOT,text=True).splitlines()
source_names+=['tools/editor/tests/crowd_arrival_contracts.py','tools/visualization/render_crowd_smoothing.py']
manifest=[{'path':n,'canonical_lf_sha256':hashlib.sha256((ROOT/n).read_text(encoding='utf-8').encode()).hexdigest()} for n in sorted(set(source_names)) if not n.startswith('test/benchmarks/reports/')]
(DEST/'source-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
table='\n'.join('| '+str(mode)+' · '+next(r['mode_name'] for r in rows if r['mode']==mode)+' |36/36 |36/36 |432 |'+f"{max(r['simulation_s'] for r in rows if r['mode']==mode):.3f}"+' |' for mode in (2,3,9))
text='''# Îlot Ground : trois familles de lissage qualifiées

Qualification ciblée du16octobre2026, parent927f4b4f.
**108/108 cas Windows et108/108 Linux**, soit1296arrivées par plateforme.
Les108paires de trajectoires complètes et d'arrivées sont identiques bit à bit.
Pic des prévisions :**110032octets,107,45KiB,sur2Mio autorisés**.
Ce lot qualifie des configurations explicites, sans changer le défaut Hermite1.

## 1. Hermite avec recherche de coordonnées

36variantes passent sur chaque plateforme :8/16sphères,trois dynamiques,
deux transformations,trois ordres. Toutes ont une courbe du plan natif retenu,
des arrivées dans les régions originales et un audit corporel/cinématique passant.

## 2. Catmull–Rom centripète

La même matrice passe36/36 Windows et36/36 Linux,avec les mêmes contrôles.
Les règles de trajectoire sont exécutées par le code natif existant ;aucun
algorithme n'est recopié dans le producteur de scènes ni dans Java.

## 3. Spline naturelle

La même matrice passe36/36 Windows et36/36 Linux. Le choix reste public et explicite ;
aucun changement silencieux de famille en cas de refus.

| Mode public | Windows | Linux | Arrivées par plateforme | Maximum simulé (s) |
| --- | ---: | ---: | ---: | ---: |
'''+table+'''

Le terrain est l'îlot Ground historique ;rayon0,3m,hauteur égale au diamètre.
Dynamiques vitesse/accélération/décélération/jerk :original3/8/12/64,
lente2/4/6/32,rapide4,5/12/18/96. Rotation90° et translation48,-24,revers/mélange19
et ordre initial proviennent des helpers historiques. Réservations et congestion
désactivées. **Seules les identités de lissage changent** face aux36entrées
originales conservées ;108sources configurées sont identiques entre plateformes.
Pas de changement des buts,corps,régions,tolérances,profils,quotas ou fenêtres.

Seuil de stagnation1,25s ;budget1800pas et cadence1/60s inchangés.
Prévisions8192pas/100000checks/2Mio ;pas d'augmentation de budget.
Le pic52296octets du routage retenu est distinct de celui des prévisions ;
aucun de ces compteurs ne constitue une mesure du RSS complet.
Séparation minimale balayée mesurée :0,0000822075m.
L'oracle indépendant vérifie toutes les paires et les limites cinématiques ;
Jolt contrôle les corps contre les triangles source à chaque frame.
La physique hôte reste non simulée.

![Mesures des trois familles](comparison.png)

Barres :médianes des six poses/ordres ;traits :minima/maxima.
Axes communs Windows/Linux. Temps simulé et mémoire retenue ;
aucun gain CPU statistique revendiqué. Les [quatre profils CPU précédents](../ground-sphere-observation-20261016/README.md)
restent une attribution datée, sans nouvel algorithme natif modifié ici.

## 4. Garde historique et erreurs du producteur

Le garde original à quatre participants passe12/12 Windows,sans changement
de configuration. Les trois nouvelles campagnes sont RUN_SERIAL,mesurées à
97,53/91,42/90,10s sous leurs nouveaux délais180s ;aucun ancien délai modifié.
Les campagnes Linux sont mesurées à69,59/68,80/70,55s,et passent toutes.

Le contrat d'entrée passe Windows/Linux :un reporter absent laisse les six
variantes en échec avec leurs résumés,au lieu de lever une seconde erreur de
lecture du rapport absent. Une famille hors du périmètre de cette campagne
positive est refusée ;cela ne retire aucun mode du catalogue natif.
L'extraction du prédicat de qualification est vérifiée sur les216résultats
conservés :aucun résultat positif changé ;pas de deuxième campagne native
identique après cette seule modification du producteur.

## 5. Conservation sans perte et revue d'architecture

Les216rapports complets sont conservés dans native-reports.zip avec leurs entrées.
Positions/routes :valeurs float32 natives,contrôle d'égalité avant stockage,
différences réversibles des mots uint32,aucune opération approximative sur les
positions. Les autres champs et scènes exportées restent en JSON.
**216égalités canoniques complètes** sont contrôlées par le writer,puis par un
décodeur indépendant relu depuis l'archive. Format inconnu,checksum modifié et
référence extérieure sont refusés. Originaux JSON conservés sous build avec
leurs SHA-256 bruts ;le réencodage conserve les valeurs,pas leur indentation.

Pour restaurer un rapport,extraire l'archive puis utiliser la recette :

```sh
python -m zipfile -e native-reports.zip /tmp/rgn-smoothing-evidence
python /tmp/rgn-smoothing-evidence/recipes/decode.py /tmp/rgn-smoothing-evidence Windows/mode-3/16-slower-identity-forward/report.json /tmp/restored.json
```

NumPy est fourni par les dépendances existantes de visualisation.
archive-manifest.json et source-manifest.json lient les membres/sources ;
checks.json,runners.json et les logs conservent les contrôles.
Le prédicat du producteur est séparé de l'I/O ;l'aperçu de courbe est capturé
depuis le plan retenu du contrôleur,comme documenté par MotionPreview.
Les familles natives gardent leurs contrats,dispatch central et kernels communs.

Aucun code natif,C/Java,schéma,défaut,baseline164,oracle ou seuil changé.
Pas de nouveau passage des anciens benchmarks ou de FFM revendiqué pour ce
lot de tests seuls. Aucun paquet vidé ni entrée retirée ;IDE :dépôt principal.
Revue A8 :pas0,025/facteur24 de projection encore à contractualiser sous
ARCH-001/KIN-001 et PLAN-001,avec aucune causalité démontrée aux refus Hermite.

## Prochaine action et limites

Étendre ces configurations aux autres topologies Ground et examiner le retour
discret Hermite. Le profil historique reste29/36 ;ses sept échecs ne sont pas
réécrits. Le [diagnostic d'attente](../ground-sphere-observation-20261016/README.md)
conserve leurs terminaisons ultérieures avec refus et seuils d'origine.
Grands refus réservés,parité C/Java de cette matrice,corps mixtes/inclinés,
physique hôte,matrices18/27,autres mondes/échelles et autres familles restent
hors de cette qualification. PLAN-001/ARCH-001 restent partiels ;les huit
grands optimums exacts Volume restent hors clôture suivant le périmètre accepté.

Rejouer :tools/test/development.py --scope editor-crowd-smoothing.
Ce scope comprend cinq CTest ;il ne certifie pas tout Studio.
'''
(DEST/'README.md').write_text(text,encoding='utf-8')
print('Published216 lossless reports and five categories')
