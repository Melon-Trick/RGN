# Publication d’interruption sous pression mémoire

Sous ARCH-001/KIN-001, depuis `e8af70118`, le défaut hérité de
`ActionStep::interrupt` est reproduit sur Windows et Linux : une allocation
refusée laisse déjà l’agent `cancelled`, son action libérée, puis fait sortir
une exception avant la sortie attendue. Le témoin conserve explicitement
`escaped=1 injected=1 state=5 path=6 pending=0` sur les deux OS.

Le correctif prépare le diagnostic par le contrat commun best effort, puis
réutilise `ControllerPreparationAccess::ClearPublication` avant de publier les
scalaires et échanger le message. Les ressources retirées restent possédées
jusqu’après les contrôles de réservation et la construction du résultat.
Aucun nouveau propriétaire global, fichier de production ou chemin concurrent.
Le clear direct et l’affectation levante sont supprimés de cette opération.

## Qualification ciblée

Trois seuls CTests avant/après par OS : `navigation-service`,
`engine-action-execution`, `engine-driven-interruption`. Les 200 anciennes
lignes de résultats natifs sont exactement conservées par OS hors fins de ligne.
Les deux unités modifiées passent leurs quatre revues Clang22 strictes/cognitives
et leurs deux contrôles de format ; l’include direct du modèle, demandé par la
première revue, est la seule différence du témoin entre rouge stable et vert.

| Catégorie | Cas/OS | Annulations | Fautes injectées |
| --- | ---: | ---: | ---: |
| Diagnostic disponible | 6 | 6 | 0 |
| Première allocation refusée | 6 | 6 | 6 |
| Toutes les allocations refusées | 6 | 6 | 6 |
| Allocation de copie de sortie refusée | 6 | 6 | 6 |
| Interruption sans autorisation de freinage | 6 | 0 | 0 |

Trois échelles et deux orientations/sens : **30 cas/cinq catégories par OS**,
24 annulations, six refus non autorisés,18 fautes injectées. Le témoin réutilise
le parcours multi-domaines existant jusqu’à une vraie action native active.
Le driver public prépare son acquittement ; l’entrée native commune le consomme
sous la faute, sans rappeler le prédicteur. Identité/requête/destination et
commande corporelle admise sont conservées ; le diagnostic indisponible reste
facultatif. Le refus non autorisé garde l’action en cours et ne publie aucun
déplacement. Les anciens parcours Engine couvrent aussi réservations,
interruption, récupération et notifications terminales dans leur périmètre.

La première version du témoin attendait l’annulation dès le premier appel du
driver ; cet appel prépare en réalité l’acquittement pour l’appel suivant.
Ce premier échec de fixture reste retenu, distinct du rouge stable du défaut.
La première référence Linux a chevauché l’édition du témoin : elle est invalide
comme référence et conservée comme telle. La référence est rejouée avec le
seul témoin restauré au parent, avant de rétablir puis reconstruire le rouge.
Aucun changement de SDK ou nouvel arbre ; les sources restent stables pendant
chaque qualification retenue. Les builds finaux reconstruisent réellement
`action_completion.cpp` et `navigation_service_tests.cpp`.

## Contrats et limites

Propriétaire : l’étape Action du Service ; contrat de publication : Motion,
réutilisé aussi par la destination. Le consommateur reste l’update/driver
existant ; les règles d’admission, de réservation, de parking et les horloges
ne sont pas déplacées ou dupliquées. Le diagnostic utilise le même refus
facultatif que les autres publications de session. Le contexte emprunté reste
synchrone/exclusif, sans réentrance pendant la transition.

Préparation/publication propres O(1) en temps et stockage fixe, sans copie de
géométrie ; le commit clear/scalaires/swap n’alloue, ne query et ne réclame rien.
Préparation du diagnostic, contrôles de réservation, construction du résultat,
refcounts/leases et destruction finale gardent leurs coûts séparés. Aucun gain
CPU/RSS annoncé, budget/défaut/ABI nouveau ou remboursement de travail.

La nouvelle fixture fournit une observation de repos : **elle ne simule pas
un arrêt ou des contacts physiques externes**. Le batch d’observations réelles,
les contacts denses partagés et les parités physiques publiques restent à
qualifier. Les autres reset/annulations ne deviennent pas globalement qualifiés.
`remaining` reste à128/222 et11 tickets actifs ; ce lot ferme seulement le
constat source d’interruption décrit ci-dessus.

## Preuves

![Mesures natives](interruptions.png)

Légende : agents annulés et allocations effectivement refusées, par catégorie
et OS. Table issue des sorties natives via le renderer existant de
`tools/visualization`. Les sources, commandes, premières erreurs, revues et logs
complets sont conservés dans `evidence.tar.xz`, indexés/dédupliqués par empreinte
dans `archive.json`. `storage.json` décrit le scratch borné16Mio et son retrait
après vérification ; aucun binaire, SDK ou worktree ajouté par tentative.

```text
python -B test/benchmarks/reports/action-interruption-publication-20261102/verify.py
```

Les commandes de rejeu exactes et la sélection temporaire des trois contrats
sont dans l’archive (`policy-red.json`, `cohort.py`, `final-*/command.json`).
Réutiliser les builds configurés via `tools/test/development.py`, sans lancer
les suites Java, Studio, CBS, Python ou benchmarks sans rapport.
