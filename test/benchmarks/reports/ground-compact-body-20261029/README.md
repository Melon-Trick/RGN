# Entrées et corps compacts de l’hôte physique Lab

Deux écarts du même propriétaire sont corrigés, sans changement d’API native,
de défaut, budget, limite physique ou algorithme de navigation :

- `AgentSettings::valid()` acceptait +infini pour rayon, demi-hauteur cylindrique,
  masse, vitesse, accélération et tolérance. Le contrat exige désormais aussi
  leur finitude, avant toute construction physique. Les signes/bornes existants
  restent conservés ; zéro demi-hauteur reste valide.
- Le scénario accepte une demi-hauteur nulle, mais le constructeur Jolt direct
  employé exige une hauteur strictement positive. Le constructeur validé
  `CapsuleShapeSettings::Create()` possède déjà la conversion en sphère ; l’hôte
  le réutilise et traite son erreur, avant de modifier le monde courant.
  Aucune seconde sélection sphère/capsule dans le consommateur.

Base : `649077261e0b9f2b81a2791d6b52ae34ec769100`. Les fichiers qualifiés et
leurs empreintes LF figurent dans [qualification.json](qualification.json).
Le rouge reproduit l’acceptation d’une entrée non finie ; aucun crash Release
antérieur de capsule compacte n’est revendiqué. Le prérequis de son constructeur
est explicite dans le [contrat Jolt livré](../../../integrations/jolt/Jolt/Physics/Collision/Shape/CapsuleShape.h),
la conversion dans son [implémentation](../../../integrations/jolt/Jolt/Physics/Collision/Shape/CapsuleShape.cpp).

## Contrat et cinq catégories ciblées

1. **Admission d’entrées.** Rouge sur l’original conservé, puis 18 variantes
   (six champs × +infini/−infini/NaN) refusées par agent, scénario et hôte.
   Une initialisation invalide ne remplace pas l’observation du corps déjà créé.
   Douze de ces formes étaient déjà refusées par les comparaisons de signe ;
   les six +infinis constituent les nouveaux refus effectifs.
2. **Géométrie réellement simulée.** 18 parcours par OS : trois échelles,
   demi-hauteurs cylindriques 0/0,5/1 avant mise à l’échelle et deux directions.
   Sphères et capsules sont de vrais corps Jolt : chute, contact avec le sol,
   hauteur de support cohérente avec rayon + demi-hauteur et repos observé.
   La vérification de hauteur utilise la tolérance de fixture 0,05 × échelle ;
   aucune tolérance de production n’est changée.
3. **Autorité, observations et reprise.** Le même corps dort, se réveille sous
   commande non nulle, se déplace, s’arrête physiquement et conserve 32 maintiens.
   Soit 576 maintiens et 72 refus de commandes/intervalles par OS, sans remplacement
   de l’observation au refus. Les observations copiées gardent leur ancienne valeur.
   Aucun mouvement, contact, sommeil ou vitesse n’est fabriqué dans les observations.
4. **Consommateurs historiques.** Trois seuls CTests par OS : `lab-agent-body`,
   `lab-ground-physics`, `lab-procedural-hills`. Les 12 CSV plats par OS sont
   identiques octet pour octet à ceux du [lot parent](../ground-exact-anchors-20261029/README.md) :
   24 arrivées et 768 maintiens conservés par ce consommateur Ground.
   Procedural hills garde ses contrôles de navigation, collisions, réparations,
   déterminisme et limites. Après ajout d’un import direct manquant, seul le
   nouveau contrat est rejoué sur les deux OS ; les sources de production sont
   les mêmes que pour les trois contrats. Aucun test Java/Studio, benchmark natif
   ou campagne de scènes étrangères au composant.
5. **Revue et coût de développement.** Trois unités en revue stricte et cognitive
   avec la configuration du dépôt ; les deux sources de production originales
   sont également revues. Le premier refus include-cleaner de la nouvelle fixture
   est conservé ; son import direct est réparé sans suppression. Les diagnostics
   effectifs sont vérifiés dans l’archive, sans les convertir en qualification
   mémoire. Le Memcheck Jolt, déjà inconclusif sur instruction libVEX non reconnue,
   n’est pas répété ; aucune propreté mémoire Jolt déduite.

![Hauteurs de support réellement observées](body-support.png)

Cercles : premier repos ; croix : repos après réveil et déplacement, couleurs
par échelle. Les deux panneaux partagent leurs axes ; les logs arrondis servent
au dessin, les assertions du test portent sur les valeurs flottantes réelles.
Le graphique zoome sur les erreurs mesurées, sans dessiner la borne de fixture50
hors cadre. Image inspectée ; aucun certificat de contact continu déduit.

`PhysicsWorld` garde le contrat d’hôte existant : proposition privée de forme,
admission d’initialisation, unique exécution Jolt et observations copiées.
Le propriétaire natif conserve Intent/Candidate/Certificate/Admission et ses
commandes, l’hôte seul avance le corps. Aucun événement global, permission de
replanification implicite ou physique copiée en Java. Les ressources de forme
restent retenues par les références Jolt ; terrain et scénario sont empruntés
sous leur durée de vie déjà documentée. Aucun gain CPU ou asymptotique annoncé.

## Diagnostic de fixture conservé

Le premier essai ajoutait un plafond local de 512 pas pour la chute. À l’échelle2,
il s’arrête encore en l’air, vitesse verticale −0,152802, sans contact : la commande
zéro est un servo de vitesse qui freine aussi la gravité, pas une chute balistique.
Ce diagnostic n’est pas présenté comme un défaut corrigé de Jolt ou du solveur.
La fixture finale consomme le plafond **déjà possédé par le scénario**, cumulatif
entre ses phases (`Scenario.maximumSteps`, défaut existant3600), au lieu d’un
second plafond local. Aucun défaut ni budget de production n’est relevé ; les
parcours Ground antérieurs gardent leur plafond2048. Les essais courts refusés
restent dans l’archive. Le repos après déplacement est observé au plus tard au
pas903, avant les32 maintiens, dans cette campagne.

Linux a passé479,3s en configuration CMake puis13,7s en génération sur le montage
Windows. Les processus sont restés vivants, avec lectures stat/readlink dans le
contrôle de propriété des includes et attente `p9_client_rpc` observée. Le même
build, CMake, Ninja et orthographe du compilateur sont conservés ; aucun SDK,
source ou cache de toolchain cloné, aucun redémarrage sur simple absence de sortie.
Le log ne mesure pas à lui seul la contribution de chaque phase ; l’optimisation
du coût des gardes reste une investigation distincte sous ARCH-001.

## Limites et suite

Qualification du corps et des entrées de l’hôte Lab, pas des parcours Engine de
tous les corps. Le contact continu/net V/A/J, mutations en vol, autres modèles
et contrats corporels restent ouverts sous KIN-001/ARCH-001. Les refus linéaires
autour de la boîte et la référence physique initiale restent conservés. Les deux
préparateurs déjà qualifiés ne sont pas rejoués pour ce seul contrôle d’entrées.
Les propriétés numériques dérivées aux amplitudes extrêmes, autres scalaires du
scénario et fraîcheur après erreur tardive de `Jolt::Update` restent à traiter ;
aucune validité universelle du scénario ni transaction physique n’est déduite.
Compteur **128/222**, 94 cases ouvertes : la case corporelle composite reste ouverte.

## Reproduction et rétention

Retour court : `tools/test/development.py --scope lab-agent-body --path
test/lab/tests/agent_body_tests.cpp --build <build-existant> --jobs 2`.
Pour une modification du propriétaire physique, ajouter ses seuls consommateurs
`--scope lab-ground-physics --scope lab-world-regression`.
Le nouveau test ne crée aucun fichier à l’exécution.

`python test/benchmarks/reports/ground-compact-body-20261029/verify.py --check-source`
relit manifestes, commandes, rouge, observations réelles, refus, revues et identités
des CSV. Il ne lance pas de navigation ni de compilation.
Les propriétaires à retirer après vérification sont décrits dans
[storage.json](storage.json) ; retrait confirmé par [cleanup.json](cleanup.json).
Archive vérifiée : 2 095 284 octets,86 fichiers,9 742 268 octets bruts.
9 611 797 octets Windows logiques de comparaisons closes sont retirés.
Scratch Linux archivé/vérifié puis retiré dans son processus propriétaire.
Les références physique initiale/historique actives sont conservées ; aucune
mesure globale du dépôt ou contraction de VHD n’est revendiquée.
