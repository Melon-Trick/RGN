# Certification de la proposition initiale puis du dernier candidat réparé

20 octobre 2026 — PLAN-001 / KIN-001 / ARCH-001. Base `502a2f06`, sources natives
livrées `f42a2b43`. **Qualification ciblée passée, intégration retenue.** Aucune
case de `remaining` close ; aucune exécution collective nouvellement qualifiée.

## 1. Défaut commun et contrôle rouge

Le fitter conservait déjà toutes les courbes certifiées historiques, puis
tentait une certification plus fine de la proposition initiale restée sans
certificat. Cette proposition peut réellement sortir du domaine autorisé,
alors qu'un état déjà réparé reste admissible mais refusé par sa capsule majorante.
Ne certifier que l'original perd cet état ; remplacer l'original par le dernier
réparé casse les courbes déjà sauvées. Les deux [ablations](../curve-repaired-candidate-20261020/README.md)
et leurs limites restent conservées.

Une fixture analytique indépendante du monde Studio varie axes, signes,
échelles, translations et sens : **72 refus sur le SDK livré**, puis 72
certifications sur le candidat. Le plateau original atteint 1,125 m, avec un
rayon de 0,0625 m sous un plafond de 1,140625 m : il est incompatible avec ce
demi-espace. Après l'unique réparation configurée, le plateau atteint 1,0625 m ;
son corps reste à l'intérieur, mais la majoration grossière le refuse encore.
Les contrôles portent ensuite sur le cubique natif et le balayage complet,
pas seulement sur les échantillons affichés. Aucun nom, indice ou seuil de scène
n'apparaît dans le comportement de production.

## 2. Contrats, propriété et ressources

Les réparations et la sélection des incumbents historiques restent prioritaires.
Après leur échec géométrique seulement, le fitter sélectionne la proposition
initiale, puis, si nécessaire, le dernier état déjà réparé, et certifie chacun
sous les mêmes contrôles. Il n'ajoute aucune réparation de nœud/tangente, aucun
lissage hôte, remboursement de requête ou modification du réglage utilisateur.
Chaque publication conserve son contrôle de source ; une révocation empêche
la restauration ou la publication. Un refus non géométrique pendant un passage
fin arrête aussi les requêtes fines des spans et candidats restants.

`CurveCertificationCandidates` emprunte les deux buffers privés déjà présents :
positions courantes et workspace de proposition. Un échange de positions choisit
l'original ; le même échange inverse retrouve le réparé. Les facteurs réparés
restent dans leur vecteur, et l'original emploie l'identité multiplicative. Ces
spans restent stables et disjoints ; aucun metadata de `PathPoint` ni Path
fourni par l'appelant n'est modifié. Une sélection réparée ne peut être réarmée.
Le certificat reste dans `CurveIntervalCertificate` ; contrôles et publication
restent dans `NavigationTrajectory`. Aucun mode, schéma, défaut, identité C ABI
ou membre de données public n'est ajouté.

Pour N nœuds, S samples et profondeur paramétrique P : sélection O(N), **O(1)
de stockage supplémentaire**, sans allocation, admission, réclamation ou callback.
Les deux buffers O(N) existaient déjà pour les réparations ordinaires. Au plus
deux passages fins O(N(S+P)), O(S+NP) sur un passage réussi sous admission globale
des samples ; pile O(P), total existant O(N+S). Oracles, tangentes, allocations et
destructions ont leurs coûts séparés. Aucun gain CPU n'est annoncé.

La première variante, à snapshot propriétaire, est rejetée : sur la même courbe
et le même SDK, le minimum admis passait de **2 900 à 2 948 octets** ; le plan ne
passait plus au cap initial de 2 900. Les buffers empruntés conservent **2 900
avant/après**, sans relever de cap. Ce résultat porte sur cette fixture Linux,
pas sur un pic RSS ou une admission de scène entière. La variante allouante
avait passé les 76 contrats Windows et Java/publication ; ces passes ne suffisaient
pas à établir sa compatibilité mémoire. Son build Linux est arrêté délibérément
après ce constat, avec reçu interrompu conservé et aucun passage Linux revendiqué.

## 3. Régressions, mémoire et revue ciblée

Le contrôle ciblé conserve **72 propositions initiales, 72 incumbents et les
3 120 propriétés linéaires**, et ajoute 72 courbes réparées. Sept contrôles de
vues vérifient les mutations des réparations ordinaires, choix original et
facteurs, stabilité des buffers/métadonnées, restauration exacte, consommation
unique, absence d'alternative identique et réparation limitée aux tangentes.
Huit contrôles tardifs couvrent six refus non géométriques, source changée et
plafond de samples. Le callback hôte reste unique. La fixture cohésive est extraite
sous `rgn_test/trajectory`, sans supprimer les anciens cas ni contourner le garde
de taille ; le corps des anciens contrôles analytiques est identique.

Clang 22 compile le fitter et les deux fixtures. ASan/UBSan instrumentent le
propriétaire modifié et le vrai test, reliés au reste du SDK de référence non
instrumenté : portée partielle. Memcheck : **11 901 allocations/libérations,
zéro erreur/fuite**, 14 410 572 octets alloués cumulés ; pas un pic RSS.

Inventaire cognitif Clang à seuil zéro, utilisé pour mesurer et non passer un
garde : sélection originale 2, sélection réparée 3, facteur 1 ; orchestrateur
hérité 114 → 120. La mesure avant porte sur le corps de `f42a2b43` sous les headers
courants ; aucune qualification globale n'en est déduite. Sa décomposition et
celle de la réparation de bordure (34) restent des constats ARCH-001 / KIN-001.
Les règles de compilation et le garde numérique restent inchangés. La revue
vérifie le contrat de valeur, l'absence de copie d'algorithme, les dépendances,
les garanties et les coûts. La revue clang-tidy finale du propriétaire passe,
après ajout des déclarations explicites des membres spéciaux inutilisés ; aucune
suppression ou configuration de lint n'est ajoutée.

## 4. Consommateurs et plateformes

Windows et Linux passent les **mêmes 76 contrats**, corpus Ground/Recast externes
édités dans les deux sens compris, puis six contrats ciblés après l'ajout des
déclarations de membres spéciaux. FFM, publication locale et **24 configurations
C / 24 Java par OS** passent. Le desktop Windows et le rapporteur sont reconstruits ;
aucune session GUI interactive n'est qualifiée. Les archives natives et objets
du propriétaire sont identiques avant/après ces trois déclarations inutilisées.
Le rapporteur Linux est identique octet par octet ; le rapporteur Windows ne
diffère que par le timestamp COFF et le checksum PE, comparaison en lecture seule.
Ces identités justifient la conservation des campagnes larges sur le code final.

Les **12 grands rejeux** passent les contrôles de non-régression et de sécurité :
aucune arrivée/fin individuelle perdue, aucun premier refus nouveau. Le flux
avant conserve 61 fins/26 arrivées, sa finition 64/26. Les verdicts natifs restent
**failed**, y compris lorsque l'audit physique passe. Les références inter-OS
conservent leurs réglages historiques distincts ; aucune parité à configuration
identique n'est revendiquée. Une non-régression ne qualifie pas la progression
collective.

Le premier build Windows échoue avant compilation sans diagnostic : une sonde
minimale reproduit la sortie 1 sans le dossier MinGW dans `PATH`, puis la sortie
0 avec ce dossier. La reprise ne modifie aucun code ni contrôle. Les premiers
probes rouges ont aussi conservé leurs erreurs de chemin et de promotion
float/double avant la compilation réelle du témoin refusé.

## 5. Performance, profils et limites de livraison

Les **21 anciens contrats de benchmark** passent : 17 binaires identiques et
quatre comparatifs à huit triplets, avec contrôles référence stables et seuils
originaux. Médianes référence → candidat : Engine 33,037 → 33,212 ms ; avoidance
63,262 → 63,222 ms ; trajectoire 84,842 → 83,656 ms ; retarget 40,108 → 39,578 ms.
Ces résultats établissent la non-régression dans ce périmètre, sans gain CPU
robuste revendiqué. Plafonds, workloads et contrôles restent inchangés.

Le profil du **SDK complet final**, 3 114 échantillons, 49 Hz, pile DWARF 32 768, conserve exactement
les faits natifs du rejeu avant hors temps muraux : zéro événement perdu et zéro
pile inconnue. Parts inclusives observées : `makeIntent` 30,31 %, sampling 16,54 %,
retarget 2,79 %, classification de segment 1,86 %, `appendArcs` 0,35 % ; ces parts
peuvent se recouvrir. Installation et JSON sont inclus. Le [flamegraph](flamegraph.svg)
et son [aperçu](flamegraph.png) sont inspectés ; le brut reste au cache Linux avec
taille/hash retenus, sans ajout de binaire au dépôt.

Trois figures proviennent exclusivement des samples natifs, inspectées avec la
même échelle des axes : incumbent, proposition initiale et dernier réparé. Pour
ce dernier, la référence livre d'abord son refus grossier ; l'illustration passe
ensuite explicitement tangente 0,5/corde 0,25, face au candidat tangente 1/corde 4,
une réparation dans les deux cas. Ce diagnostic géométrique n'est ni une mesure
CPU équivalente ni une parité de configuration. Le premier export raté, qui
changeait involontairement la réparation, est conservé avec son refus.

Avec le SDK final, le proposant implicite privé utilisant le noyau partagé
termine trois prévisions conditionnelles, sans relance : **5 293/8 192 pas**,
**2 016 paires initiales / 64 764 audits mobile/attente**, fin virtuelle 54,38 s
sous l'horizon initial de 60 s. Cela ne qualifie ni admission mémoire globale,
permission de continuation ni publication/exécution collective. Les neuf grands
refus Ground restent ouverts. Ensuite restent l'ordre/dépendances, les alternatives
spatiales et la transaction collective, puis incrémental/fields, formations et GPU.
PLAN-001 / ARCH-001 restent partiels ; le périmètre CBS borné accepté est conservé.

Vérification autonome : `python test/benchmarks/reports/curve-repaired-certificate-20261020/verify.py`.
`evidence.zip` conserve recettes, sources gelées, sorties rouges, variante allouante
rejetée, validations positives et refus historiques. Les gros rapports projetés
gardent les issues et empreintes des originaux ; les deux flux Linux avant sont
retenus intégralement. Aucun SDK, exécutable ou brut perf n'est versionné.
