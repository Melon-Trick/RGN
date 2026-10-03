# ARCH-001 / PLAN-001 — contrat d'occupation physique CBS

`reservation_cbs_occupancy.h` définit le contrat statique `CbsOccupancyOracle`
et les valeurs d'entrée/résultat. Le moteur de recherche ne possède plus la
définition de `CbsFixedOccupancy`. `cbs/physical_occupancy.h` implémente le
parcours des tiers conservés puis des participants fixés ; `cbs/occupancy_admission.h`
consomme le contrat pour comptabiliser les refus et mettre à jour le diagnostic.
La composition reste explicite dans `ReservationCbsScheduler`.

Un rejet par tiers remplace le témoin ; un rejet par restriction de participant
conserve le diagnostic précédent. Une exception ne publie ni diagnostic ni
compteur de témoin ; le travail déjà consommé reste chargé. Les vues et callbacks
sont empruntés uniquement pendant la prévision synchrone sous verrou partagé.
Aucune allocation/copie de callback, rétention ou publication ajoutée.

Préparation **86 → 68**, contrôle physique **8**, admission des diagnostics **3**.
Les requêtes continues, marges, holds, ordre et allocations restent inchangés.
A11 reste ouvert sur capture/capacité, services de paires et admission de recherche.
Aucun nouveau mode public ni changement d'identité ou d'ABI.

## Validation Linux Clang 22 Release

- **10/10** CBS ciblés après la séparation finale des headers. Substitution
  d'oracle pour acceptation, rejet tiers/participant et annulation sans publication.
  Requêtes observées : ordre, sortie anticipée, propre restriction ignorée,
  timestamps/holds, marge simple du tiers et double marge des participants,
  comptage exact et propagation du contrôle.
- Dix-huit croisements physiques transformés : échelles 0,125/1/1 024,
  trois axes, permutation des participants et translation. Collision simultanée
  refusée, départ décalé certifié, témoin tiers égal à l'oracle continu partagé.
- **17/17** CBS/Recast Dungeon/Undulating, routes fixes/catalogues, éditions
  et deux sens ; **35/35** coordination et Java FFM/Spotless/Javadoc/publication
  locale. Les refus d'allocation et contrôles de publication historiques restent.
- **6/6** cartes Studio à deux workers ; Volume isolé **139,720 s**, timeout
  original 240 s. Douze scènes / 36 arrivées et huit refus distincts au quota
  original 65 536 ; rapports bruts conservés. Les
  [images des mouvements inchangés](../studio-coordination-maps-20261003/README.md)
  ne qualifient pas les catalogues à 24 ni les autres blocages locaux.
- Les campagnes étendues précèdent le déplacement final de l'adaptateur de
  diagnostic dans son propre header et l'ajout de son test d'annulation.
  Après recompilation, objet natif CBS, binaire catalogue et runner Studio sont
  **identiques octet par octet** ; les dix tests ciblés sont rejoués. Ce contrôle
  évite de répéter les cartes après un changement de frontière sans effet binaire.
- Clang-tidy strict propre dans les deux unités ; inventaire cognitif au seuil
  zéro, sans nouveau seuil accepté. Gardes identité RGN, imports Java, IDE et diff.
- Six contrôles d'extraction : champs de l'occupant, préfixe complet de capture
  et ordre d'allocation, arguments des deux familles de requêtes, diagnostic
  séparé et suffixe recherche/coût/paires/sortie inchangé. Ils complètent les
  tests sans constituer une preuve universelle de comportement.

La revue conserve la durée de vie du verrou/cache/indices/resource et la
publication séparée. Les domaines relatif/général partagent le même consommateur
d'occupation ; aucun parcours dupliqué dans Java ou Studio. Les conflits de
paires et la capture restent dans la préparation, explicitement sous A11.

## Comparatif contrôlé

Référence **f8027ac0**, binaire et source préservés avant extraction. Copie WSL
sur c738208c ; sept sources candidates LF hashées, référence complète à
reconstituer depuis f8027ac0, configuration et producteurs conservés.

Huit alternances référence/candidat/contrôle, un warmup, politique historique
10 % / 5 ms : **41 métriques exactes sur 26 logs**, catalogues physiques
2/16/64/128 dans les deux sens. Processus **1 141,90 → 1 139,00 ms** ;
natif avec lancement **1 094,43 → 1 091,36 ms**, MAD **9,33 / 7,77 ms**.
Gardes et contrôles référence bidirectionnels **passed**. Cette variation ne
démontre pas une accélération générale.

Les deux catalogues Volume 24 restent refusés au million de contrôles.
Les [critères et sources CBS](../../../../docs/cbs_scalability.md) guident la
suite : terminer les frontières de préparation, puis mesurer les postes de
travail avant de renforcer les bornes/sélection, sans modifier les quotas.

`evidence.zip` : **202 entrées**, **2 225 340 octets**,
SHA-256 `6572b144cc6ea5710178cc3e26624824f42b14654e3e6e69741113e366a8c3e3`.
Le manifeste vérifie tailles/hashes et le contenu de l'archive est relu.
Les essais de compilation refusés puis corrigés sont conservés ; seule la
qualification finale est annoncée. Aucun scan global ni autre plateforme validé.
