# Objectif RGN

## Tâche courante — Résidence régionale partagée sous plafond

U07, U08, U10, U11 et U18. Le [premier lot](docs/navigation.md#regional-detail-observation)
a établi la référence synchrone et expose la révision du détail manquant après
le raffinement. À 128 fenêtres, Ground cumule une médiane de 487,721 ms de
fournisseur sur 1 925,732 ms de préparation propriétaire. Volume cumule
2,705 ms sur 151,425 ms. Mesurer le gain réel par domaine et en particulier
quand plusieurs agents réutilisent les mêmes données.

Ajouter la résidence au point de composition du fournisseur régional existant.
Distinguer le détail immuable des sources de mouvement préparées par profil
et des budgets de requête. Définir la clé à partir de l'identité du monde,
de la région et de sa révision, du domaine et de la provenance de construction
de la géométrie. Deux profils ne partagent que le détail construit sous des
paramètres compatibles. Les sessions gardent leurs sources et leur autorité.
Le détail encore emprunté reste chargé au propriétaire mémoire. Utiliser des
réservations explicites avant construction et séparer l'échec du quota de
celui de l'allocateur. Cibler un propriétaire synchrone sur ce lot. Les callbacks
et les ressources restent sous leur discipline actuelle.
[LCM, résidence et préchargement](https://lcmnav3d.github.io/settings.html) ·
[Epic, tuiles résidentes](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh) ·
[Mercuna, données tuilées](https://mercuna.com/documentation/unreal-user-guide/) ·
[ISO C++, propriété partagée](https://eel.is/c++draft/util.smartptr.shared.const).

Le banc existant mutualise du détail par références faibles, avec des identités
propres à son corpus. Une politique faible libère le payload dès la dernière
sortie et ne profite qu'aux usages simultanés. Une politique par agent répète
les constructions. Évaluer une résidence forte bornée et l'éviction du
détail libre, avec mesures à froid et à chaud avant de choisir la structure
d'index et l'ordre d'éviction. Comptabiliser les objets de contrôle, candidats
et baux, au même titre que le payload. Lorsque toutes les entrées sont encore
empruntées, refuser explicitement l'acquisition hors plafond. Décrire la
complexité du chemin courant et du chemin de pression.
[Recast, cache de tuiles](https://recastnav.com/classdtTileCache.html) ·
[Contrat physique régional](modules/rgn-kernel/include/rgn/planning/regional_movement.h) ·
[Quota PMR RGN](modules/rgn-kernel/include/rgn/support/quota_resource.h).

Prochaine action. Vérifier la propriété des GroundMesh et Volume dans
`regional_geometry` et les alias du banc partagé, puis choisir la composition
qui conserve un seul chemin de préparation de source. Prioriser les catégories
construction unique et réutilisation, incompatibilité de révision/profil,
refus en pression avec données empruntées, libération finale et parité physique.
Comparer à la référence avec les mêmes parcours, quotas et groupes d'agents.
Documenter les mesures avant de cocher le lot et passer à l'exécuteur hôte.
[Plan complet](docs/navigation.md#regional-streaming-plan).

U30 demeure dans la [matrice native](docs/build.md#native-platform-matrix).
Le périmètre d'intervention reste RGN.
