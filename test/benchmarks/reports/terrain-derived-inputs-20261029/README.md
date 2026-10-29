# Frontières numériques Terrain/hôte — ARCH-001 / KIN-001

Le probe UBSan retrouve trois conversions indéfinies avec des réglages scalaires
finis/admis : fréquence trop grande, étendue débordante et lookup NaN. Une boîte
aux champs finis produit aussi dix triangles non finis tout en laissant le
terrain déclaré valide. Les sources/commandes et diagnostics avant correction
sont conservés. Le même probe corrigé retourne0 dans ses cinq modes : refus de
construction pour fréquence/étendue/boîte, NaN explicite pour lookup invalide,
terrain ordinaire toujours valide ; aucun diagnostic UBSan ni triangle non fini.

La cellule de lattice vérifie `floor(coordinate)` et son voisin avant conversion
en int32. La comparaison double évite l’arrondi de `INT32_MAX` en float.
Les poids nécessaires, échantillons et sommets produits doivent être finis.
La validité d’une boîte partage le même calcul de sommets que sa production ;
un append refusé conserve la géométrie déjà détenue par l’appelant.
Les paramètres restent choisis par l’utilisateur : aucune fréquence/cellule
maximale arbitraire, aucun défaut ou budget relevé. La représentabilité dépend
des produits réellement utilisés, de la grille et des octaves configurées.

Une amplitude nulle ne demande pas de cellule de bruit représentable. Les termes
ordinaires conservent leur ordre binary32, y compris quand l’amplitude est nulle.
Un lookup non fini retourne NaN avant conversion d’indice ; les requêtes finies
hors grille gardent leur clamp et le terrain invalide son ancien résultat zéro.
World refuse une position d’obstacle dérivée non représentable avant mouvement,
force ou Update, avec `unrepresentableObstacle` ajouté après les causes existantes,
ancienne observation et temps consommé zéro. Son candidat initial est également
refusé si la position initiale déborde. Un obstacle stationnaire ne demande pas
de phase temporelle représentable ; ce cas reste accepté.

La construction privée produit un champ, puis vérifie les triangles avant
d’admettre le certificat immuable. Le calcul par cellule est une proposition
pure séparée de la topologie/publication. La première version du constructeur
atteignait une complexité cognitive30 au seuil25 ; extraction de `sampleHeight`,
ancien chemin retiré, aucun seuil ou suppression de diagnostic modifié.
Le certificat reste une preuve de génération finie, pas de collision ni de
compatibilité de toute géométrie/corps avec Jolt.

| Catégorie | Vérifications par OS |
| --- | --- |
| Lattice et étendue | 27 cas sur trois résolutions/trois échelles, plus une étendue débordante |
| Poids et identités nulles | 6 cas sur2/4/12 octaves, refus des poids nécessaires et champs plats conservés |
| Boîtes dérivées | 6 refus, trois axes/deux signes, append existant conservé |
| Lookup | 6 refus NaN/inf et deux clamps finis |
| Cibles physiques | 2 refus, continuation réelle16 pas et identité stationnaire admise |

Huit seuls CTests par OS passent : cinq Lab, Jolt runtime, génération de document
et primitives de boîte. Après l’extraction du seul calcul Terrain, quatre seuls
consommateurs sont rejoués par OS. Les cinq unités passent strict/cognitive dans
leurs versions décrites : Terrain final, les quatre autres inchangées depuis le
lot huit. Neuf tests Python de scopes Windows passent. Pas de campagne globale
Native, Java, Studio, CBS ou benchmark supplémentaire.

Par OS :12 CSV plats et quatre fichiers procéduraux identiques au parent ; le
résumé complet reste identique hors `metrics.initial_query_milliseconds` et
`metrics.wall_clock_milliseconds`. Statuts, routes, frames, événements et temps
simulé restent comparés. Le fingerprint des primitives Windows est conservé :
`8105901494783627825`, extrait des reçus JUnit parent/actuel.

Le certificat évite de revalider des boîtes immuables à chaque lecture. Probe
instrumenté par wrapping du seul validateur de boîtes, même résultat de hauteur :

![Appels mesurés](certificate.png)

Pour128 lectures sur1/16/128 boîtes,256/4096/32768 appels disparaissent. O(B)
devient O(1) pour ce check ; construction, stockage du terrain, allocations,
trigonométrie et reclamation conservent leurs coûts documentés dans le code.
Ce comptage n’est ni un gain CPU mesuré ni une qualification mémoire globale.

Limites ouvertes : autres dérivés des corps et préconditions numériques propres
à Jolt, panne d’allocation, contacts/support et progression physique arbitraire.
Des expressions mathématiquement calculables avec un autre ordre/précision
restent refusées si les intermédiaires binary32 nécessaires ne le sont pas.
Ne pas assimiler des réglages valides à une génération réussie, ni ce certificat
à une transaction de physique externe. Compteur remaining128/222 inchangé.

Rapports sous `/tmp`, archives vérifiées et scratchs retirés ; mêmes caches et
outils, aucune reconfiguration/copie SDK. L’archive conserve sources, probes,
commandes, constat cognitif et reçus ;24 captures partagent leur représentation
Linux avec conversion de fins de ligne réversible.
Après vérification,161 fichiers/18 080 676 octets logiques Windows sont retirés
du propriétaire clos et des trois sorties possédées. Archive :2 865 708 octets,
plus la table PNG inspectée. Aucun scratch Linux du lot ne subsiste ; caches et
références sont conservés, sans compaction VHD revendiquée.

```powershell
python -B -X utf8 test/benchmarks/reports/terrain-derived-inputs-20261029/verify.py --check-source
```
