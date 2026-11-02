# Parcours physiques collectifs privés

Le lot prolonge `237ef215f` : le préparateur collectif reçoit par emprunt le
profil effectif du contrôleur, puis la fixture choisit ses commandes à partir
des intentions natives. Le même Service, les mêmes requêtes et le même monde
Jolt passent par observation, préparation commune, admission, publication,
application unique et acquittement jusqu’au repos réellement observé.

## Validation retenue

Seuls les scopes `service-destination`, `lab-shared-scene`,
`lab-physical-cohort` et `lab-agent-body` sont exécutés : seize CTests par OS,
Windows MinGW et WSL Ubuntu. Les quinze sorties historiques communes gardent
exactement leurs **14 013 lignes** ; le contrat agent/body supplémentaire passe
sans référence historique dans ce lot. Les cinq sources compilées correspondent
aux dix revues stricte/cognitive qualifiées et aux cinq vérifications de format.
Les commandes, sources et reconstructions effectives sont archivées.

Chaque OS termine trente parcours, soit **72 arrivées corporelles** : individuel,
contacts denses, refus de permission en mouvement, invalidation de source en
mouvement et contact au sol. Chaque catégorie comporte six variantes combinant
échelle, forme, rotation et ordre de requêtes/insertion de la fixture existante.
Les douze refus intermédiaires ne publient aucun préfixe, ne stoppent pas les
corps et conservent leur cause. Une commande explicite de l’hôte autorise ensuite
une nouvelle tentative avec observation courante et crédits cumulés ; aucun retry
automatique ni renouvellement de grant. Les résumés et traces sont identiques
entre OS.

Par OS : **2 510 Updates vivants**, 2 522 prévisions communes, 2 510 acquittements
de groupe / 6 180 reçus corporels, et 152 observations de paires en contact
(non des contacts uniques). Les arrivées exigent vitesse linéaire/angular et
accélération observée nulles, dans la tolérance effective publique de destination
résolue. Le plafond de fixture est fixé avant campagne à 256 tentatives et
2 305 crédits cumulés ; les réglages et défauts de production restent inchangés.

![Parcours Windows, comptes mesurés](journeys.png)

Les colonnes donnent les parcours, les corps arrivés, les refus intermédiaires
et les vrais Updates vivants. Les lignes permission/source incluent la reprise
explicitement autorisée, sans compter deux fois le préfixe déjà appliqué.

## Cause numérique et correction technique

La première campagne conserve dix-huit arrêts natifs : un vecteur binary32
direction × vitesse peut dépasser de quelques ULP sa vitesse déclarée quand
la norme est évaluée en double. Le garde natif refuse correctement la réponse.
`VelocityControlMap::controlForSpeedPreference` projette explicitement l’offre
sur la plus grande échelle binary32 admissible, puis exige l’inversion exacte
de la carte de commandes. Aucune marge cachée ni tolérance de collision/vitesse
assouplie. Le résultat reste une préférence, pas un certificat physique ; la
réponse Jolt réelle passe toujours l’admission native. L’ancien `controlFor`
reste inchangé. Cinq catégories numériques / trente exécutions par OS couvrent
dépassement arrondi, valeur admissible inchangée, borne nulle, bornes invalides
et carte singulière. La complexité et les hypothèses IEEE sont commentées au code.

Deux erreurs de compilation de fixture, puis l’assertion lisant le champ brut
`arrivalTolerance=0` au lieu de son getter effectif sont conservées. L’inclusion
directe manquante trouvée par la première revue est corrigée. Les campagnes de
diagnostic ne sont pas présentées comme des parcours complets réussis.

## Architecture et limites

Intent appartient au contrôleur ; Candidate à la préparation privée ; la capture
physique et l’admission native fournissent leurs garanties distinctes ; Admission
revalide source/permission avant publication ; Jolt reste l’unique autorité
d’application, puis Service acquitte les faits observés. Le profil est un emprunt
synchrone, jamais retenu par un agent ou un adaptateur. Aucun nouvel état persistant,
mode public, ABI ou algorithme CBS. Le helper de commandes appartient au backend
Lab ; les fixtures restent dans `tests/support/shared_scene`.

Ces parcours utilisent un provider **Volume**, avec des contacts Jolt au sol.
Ils ne qualifient pas la navigation Ground, CBS, les actions/formations, le replan,
les contacts arbitraires ni les parités publiques Engine/C/Java/Studio. Le but
est l’extrémité résolue par le provider, pas une position externe non projetée.
Les mouvements sont linéaires à rotation contrainte sous le contrat existant de
la scène. L’instant reste déclaré par l’hôte. ARCH-001/KIN-001 restent ouverts,
compteur global inchangé à 128/222. Aucun gain CPU annoncé.

## Reproduction et stockage

`python -X utf8 test/benchmarks/reports/service-joint-journeys-20261102/verify.py`
vérifie sans compilation tous les octets archivés, les sorties, revues, commandes,
sources et métriques. Le script de campagne conservé utilise exclusivement
`tools/test/development.py`, ses quatre scopes explicites et les arbres configurés
existants, sans copie du SDK ni binaire conservé. `archive.json` associe les noms
logiques aux membres canoniques dédupliqués ; les échecs restent consultables.
`storage.json` décrit le plafond scratch de 16 Mio et son retrait après vérification.
L’absence finale de `/tmp` ne prouve pas sa rétention historique intégrale.
