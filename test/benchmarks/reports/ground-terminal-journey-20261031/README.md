# Ground privé : trajets complets avant échéance

ARCH-001/KIN-001,31 octobre2026. Référence `0b287e17` ; seul consommateur de
qualification Lab modifié. Le noyau de navigation, les API C++/C/Java/Studio,
les défauts et les algorithmes restent inchangés. Ce lot ne livre pas un mode
physique SDK. Il raccorde les propriétaires déjà qualifiés dans un trajet réel.

## Résultat et périmètre

Sur48 variantes par OS, le consommateur composé termine **9 allers-retours**
et **12 allers**. Le mode historique termine0 aller-retour et1 aller. Les
39 trajets incomplets ne sont pas déclarés passants :

| Issue finale | Cas par OS |
| --- | ---: |
| Aller-retour physique complet |9 |
| Refus natif d’ajustement dynamique |26 |
| Refus natif de support |9 |
| Plafond avant fin ordonnée |3 |
| Refus du certificat dynamique terminal au retour |1 |

Les neuf refus de support comprennent huit refus initiaux et un retour refusé
après aller réussi. Les deux autres allers sans retour sont un refus d’ajustement natif et un
refus terminal. Aucun refus ne devient une relance, un autre seed implicite, une
augmentation de quota ou un succès de test.

Corpus : capsule/servo Ground privé, scène connue immuable, trois échelles,
deux axes et deux sens ; plat linéaire et barrière linéaire/splines7/8. Les
plafonds initiaux restent2048 vrais pas par sens,4096 sur l’épisode. Le ledger
parent unique autorise81 920 000 opérations physiques comptées, préparation,
replays et applications comprises ; libérer la mémoire ne rend aucun crédit.
Ce compteur n’est pas une durée CPU ni le nombre d’itérations internes Jolt.

Les48 CSV et sorties historiques par OS sont exactement conservés. Les36
trajectoires du nouveau mode n’atteignant pas le premier but restent également
identiques aux CSV originaux. Le CLI historique `--ground-attempt` reste actif.
Les CSV régénérés identiques ont été retirés après vérification de leur hash ;
leur original demeure dans l’archive de référence.

## Composition et autorités

| Contrat | Propriétaire réutilisé |
| --- | --- |
| Intent | Agent/route Engine, configuration et horizons explicitement fournis par la fixture |
| Candidate | Driver natif ; préparateur terminal commun, sans application World |
| Certificate | Continuation physique partagée et politique Ground, source/horloge/feuille fixes |
| Admission | Tentative World et checkpoint du contrôleur, revalidation du suffixe restant |
| ExecutionAuthority | World seul effectue le pas ; protocole terminal conserve phase et acquittement |

`AttemptJourney` compose ces contrats ; il ne recopie ni la recherche de
contrôles ni le replay terminal. Le driver doit d’abord constater une fin de
chemin ordonnée valide. Le candidat terminal complet est préparé **avant**
échéance, avec le seed observé/appliqué existant, huit pas d’approche et64 de
repos explicitement choisis dans cette campagne. Il est refusé si ses72 pas
ne tiennent pas dans le temps restant. La commande native préparée à cette
frontière reste non appliquée, son travail demeure consommé.

Le protocole commun recertifie le suffixe avant chaque application réelle ;
son état refusé est terminal. Le reçu original et les effets déjà réalisés
sont conservés ; un checkpoint du contrôleur ne prétend pas annuler la physique.
Le temps écoulé avance sur un reçu ayant réellement terminé un pas, y compris
s’il rapporte un échec. Aucun forecast n’est exécuté après le plafond.

Observer précède une nouvelle tentative : dans ce World fixe et sérialisé,
un corps déjà endormi par le solveur, deux vitesses réelles nulles, un but dans
le rayon résolu et une fin de chemin ordonnée permettent de finir sans nouveau
pas, capture ni permission. Cela peut arrêter la consommation du suffixe devenu
inutile ; ce n’est ni un reset de vitesse ni un contrat de maintien futur. La
source est revérifiée avant validation du curseur. Le compteur ne change pas.
Les contrôles de domaine restent dans leurs propriétaires ; aucun grant n’est
caché dans les logs ou le compteur de travail.

Le checkpoint et les propres prédicats d’observation ont un coût O(1) et une
mémoire auxiliaire O(1), hors parcours/allocation/callback du contrôleur et de
l’oracle. Le replay conservateur de chaque suffixe reste O(H²) sur H pas, avec
les coûts backend/certification exclus de ce seul compte ; aucune optimisation
asymptotique ni accélération CPU n’est revendiquée. Les détails du propriétaire
restent dans le rapport d’extraction précédent.

## Validation ciblée

Un seul CTest `rgn.lab-physics-branch` par OS, via le scope explicite
`lab-physics-branch`, sur les arbres configurés existants. Aucun Java, Studio,
Recast ou benchmark étranger relancé. Les cinq catégories permanentes couvrent :

- Le refus historique sous les mêmes limites, conservé comme témoin.
- Un aller-retour physique complet avec terminal explicitement activé.
- Un second aller-retour à échelle/axe différents.
- Douze sources réellement mobiles : refus typé d’horizon, aucun pas ajouté.
- Douze repos réellement observés : arrivée avec zéro opération physique ajoutée.

Les anciennes sorties du CTest sont identiques avant le nouveau bloc. Les
six revues strictes/cognitives des trois fichiers C++ passent au seuil25
inchangé ; LLVM22 vérifie leur format. La première extraction du diagnostic
avait oublié le paramètre de jambe ; échec de compilation conservé puis réparé.
Les essais de fixture et diagnostics intermédiaires restent dans les preuves.

Le seed de la nouvelle proposition native a été essayé sur quatre pilotes.
Il améliore un cas mais régresse un autre ; ce changement a été rejeté. Le seed
antérieur est conservé partout, sans choix selon l’identité de la scène. Les
commandes, sources et résultats de cet essai sont archivés, sans être présentés
comme qualification de la version finale.

Les matrices finales `completed-{windows,linux}` et leurs références
`legacy-completed-*`, les tests `confirmed-*`, les revues `confirmed-review`
et les contrôles de hashes sont décrits dans [qualification.json](qualification.json).
Les arrivées vérifient le but résolu, les deux vitesses nulles et les limites
originales. Les observations source et acquittements sont joints par frame,
sans trou ni interpolation ; les21 arrivées de jambe par OS sont contrôlées,
y compris les trois trajets dont le retour refuse.

![Trajets réels et toutes les issues](actual.png)

La couleur indique l’échelle. À gauche : avance projetée sur la direction
aller ; au centre : vitesse réelle, toutes deux divisées par l’échelle. L’axe
horizontal compte les frames physiques. À droite : résultats de tous les48
cas, vert aller-retour, jaune aller seul, gris aucun aller. Les courbes ne sont
pas des forecasts ; la figure a été inspectée.

## Profilage et limites ouvertes

Le wrapper `perf` installé n’a pas l’outil correspondant au noyau WSL.
Callgrind3.22 sur le binaire Release réutilisé s’arrête par SIGILL dans le contact
Jolt SIMD, sans timeout. Le hash du binaire et le log LibVEX sont conservés.
Cet essai précède l’ajout de l’observation sans commande ; il identifie sa
version exacte et ne qualifie pas la version finale. Callgrind compte par
défaut les instructions Ir ([manuel officiel](https://valgrind.org/docs/manual/cl-manual.html)) ;
la sortie partielle n’établit ni coût complet ni temps CPU. Aucun compteur
partiel n’est utilisé pour une annonce de performance ou une flamegraph.
REG-002 conserve ce besoin d’outillage compatible.

Prochaine action : admissibilité commune dynamique/support, particulièrement
les25 refus initiaux de fit sans candidat admissible échantillonné et les huit refus de
support initiaux après finalisation dynamique ; garder leurs témoins et les
variantes. Les trois plafonds avant fin ordonnée ne bénéficient d’aucun raccourci
terminal. Les retours encore refusés restent des échecs distincts.

Le corpus ne qualifie ni scène mutée, réentrée hôte, autre corps, foule dense,
agent inconnu, maintien futur ni capacité publique de contact/parking. Aucun
cas composite de `remaining.md` n’est clos :128/222,11 tickets actifs.

## Stockage et reproduction

Scratch du lot borné à64 MiB, aucun SDK ni worktree copié. Commandes et données
positives/négatives dans `evidence.tar.xz`, avec déduplication par contenu et
vérification de chaque alias dans `archive.json`. `storage.json` indique le
retrait du seul scratch possédé ; arbres configurés et références conservés.
La présence finale de `/tmp` ne prouve pas une rétention historique complète.
Le renderer partage le parseur de données natives avec le contrôle de
qualification ; ses chemins d’entrée/sortie sont explicites.

Stockage clos :1 283 fichiers,31 606 425 octets de scratch Windows vérifiés
puis retirés ; archive1 133 984 octets. Scratch Linux final absent (zéro fichier
à cette vérification), sans prétention de rétention historique complète.
