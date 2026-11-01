# Proposer depuis l’actionneur capturé, puis vérifier la réponse réelle

1er novembre 2026, ARCH-001/KIN-001. Diagnostic parent `5c347dda1` ; port
natif livré séparément par `38a779bf3`, [contrat et preuves](../motion-driver-proposal-20261101/README.md).

| Mêmes 48 parcours privés par OS | Windows avant / après | Linux avant / après |
| --- | ---: | ---: |
| Allers-retours réellement terminés | 25 / 40 | 24 / 40 |
| Allers réellement terminés | 30 / 43 | 30 / 43 |
| Anciennes réussites, CSV et travail exactement conservés | 25 / 25 | 24 / 24 |
| Refus natifs finaux | 18 / 1 | 19 / 1 |
| Refus de support finaux | 4 / 6 | 4 / 6 |
| Refus de certificat terminal | 1 / 1 | 1 / 1 |

Les deux refus de support supplémentaires et le refus natif restant arrivent
après une progression qui échouait auparavant plus tôt. Aucun refus n’est converti en arrivée, aucune
limite relevée. Les huit cas restants par OS sont conservés ; ce lot ne ferme
ni ARCH-001/KIN-001 ni une capacité physique publique générale.

## Cause et correction partagée

Le témoin préalable propose sans application un contrôle conservant la vitesse
source à partir des propriétés réelles de l’actionneur. Sur les 18 captures
refusées nativement Windows et les 19 Linux, sa réponse rejouée passe les limites
natives et le support. Les quatre captures de refus géométrique par OS gardent
leur refus de support. Le diagnostic ne fait que deux opérations supplémentaires
dans le ledger parent ; mêmes états, CSV et anciens résultats hors ces crédits.
Son helper temporaire est retiré des sources ; patch et preuves restent archivés.

La branche fermée fournit maintenant une observation d’actionnement possédée :
vitesse, gravité, facteur de gravité, amortissement, inverse de masse réellement
stocké, plafond physique de vitesse, masse utilisateur, accélération de servo et
force déjà accumulée. Ces valeurs sont reconstruites depuis les records déjà
possédés, à l’exception de la force capturée supplémentaire. Les 90 variantes de
replay vérifient leur égalité exacte avec le producteur vivant puis détruit.

Le fournisseur physique implémente le port facultatif existant. En mouvement
libre, avec `r = masseUtilisateur × inverseMasse`, `q = 1 − amortissement × dt`
et `b = gravité × facteur + forceAccumulee × inverseMasse`, la réponse non limitée
est `r × consigne + q × ((1 − r) × vitesse + dt × b)`. L’inverse propose une
consigne pour conserver la vitesse observée. Il n’inverse pas l’inverse de masse
arrondi pour inventer la masse utilisateur et ne modifie pas le servo appliqué.

La map explicite des sept contrôles est extraite de son ancien propriétaire,
avec le même calcul direct ; ses huit consommateurs de support incluent son
nouveau propriétaire sans dépendance transitive au driver. Son inverse de norme minimale `Aᵀ(AAᵀ)⁻¹` propose
uniquement sur les maps de rang ligne complet avec résultat représentable et
normalisé. Singularité, entrée non finie ou résultat hors domaine refusent la
proposition ; aucun epsilon, clamp ou réglage caché n’est ajouté. Ce calcul
n’est pas un solveur complet des commandes redondantes sous contraintes.

Contacts, clamps, arrondis et jerk peuvent invalider la proposition libre.
Le véritable rollout fermé, les portes natives/support, la réponse immédiate
finale et l’admission restent donc obligatoires. Le décorateur de diagnostic
transmet cette capacité sans intégration supplémentaire de son côté.

## Architecture, coûts et validation

Motion possède l’objectif et la sélection ; Lab possède la physique et ses
faits capturés. L’interface ne dépend pas de Jolt. Intent reste la cible,
Candidate le contrôle privé, Certificate les faits réellement vérifiés ;
Admission et l’unique ExecutionAuthority World conservent source, permission et
acquittement. Aucun candidat ne modifie le monde vivant. Les producteurs anciens
sans observation d’actionnement gardent explicitement la capacité absente.

La branche gagne exactement 16 octets déclarés (1360 → 1376), couverts par le
budget existant ; aucun paquet complet n’est dupliqué dans sa mémoire retenue.
Assemblage en O(1), sans requête backend supplémentaire ; inverse du servo en
O(K), map en O(K²D + K³), K=3 axes/D=7 contrôles, stockage de pile O(K²+D).
Pas de cache ou allocation propre ; intégrations, callbacks, locks, solveur,
allocations et destruction gardent leurs coûts distincts. Aucun gain CPU annoncé.

Les cinq seuls contrats directs passent par OS ; après les corrections
d’includes, seul Lab est reconstruit et rejoué. Douze variantes/cinq catégories
physiques, six variantes/cinq catégories natives, 90 captures physiques et
transparence du décorateur sont contrôlées. Les anciennes sorties Lab sont
exactes hors nouvelle ligne de test et layout +16 octets. Les 44 revues finales
stricte/cognitive sur les 22 fichiers et le format passent sans seuil relevé.
Les premiers échecs d’includes/catalogue restent conservés, exclus des passes.

Les 48 parcours par OS utilisent toujours 64 pas de repos, huit d’approche,
2048 pas maximum par jambe et leurs crédits existants. Cinq rejeux ciblés par OS
après la dernière compilation gardent exactement leurs CSV/stdout. Sur trois
meshes Recast, versions éditées et les deux sens : 60 requêtes par OS, 48 candidats
vérifiés et 12 refus avant fit, sorties exactement conservées. Ce contrôle ne
prouve pas une arrivée physique sur Recast.

![Résultats natifs avant/après](journeys.png)

Vert : aller-retour ; orange : aller seul ; gris : aucun aller. Même échelle
de 48 cas. [Qualification](qualification.json), [index des preuves](archive.json)
et [stockage](storage.json). Les anciennes réussites gardent leurs références de
CSV vérifiées ; les CSV modifiés sont compressés. Arbres configurés réutilisés,
aucune copie de SDK/binaire, scratch propre archivé puis retiré après vérification.

Suite : expliquer les six refus de support depuis la source géométrique et le
contrat commun de segment ; conserver le refus natif sur la nouvelle capture de
`barrier-linear-3` (237 updates) et traiter le certificat terminal restant.
Pas de relance implicite, exception par fixture ou preuve d’infaisabilité déduite
de cette campagne finie. Perturbations, dense, autres corps et ports restent ouverts.
