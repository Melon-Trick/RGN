# Requêtes corporelles invalides

KIN-001 / ARCH-001 / REG-002, 28 octobre 2026. Base
`0cf3fa0a459a53f7eb4f035fb690e41256cf1026`. Portée : les entrées de
`BodyAudit` et son consommateur direct `makeGroundBodySupport`. Aucun changement
du SDK C++/C/Java, des réglages utilisateur, des tolérances ou des budgets.

Le rouge Windows compilé reproduit une position NaN au départ d'un balayage :
`unrefused_body_query_contact=0`. L'adaptateur retournait donc « aucun contact »
sans signaler que la requête était invalide. Les deux versions exactes du test
rouge, les trois sources de base et les reçus restent dans l'archive ; le second
rouge observe explicitement la valeur retournée.

Le propriétaire de collision vérifie maintenant les ancres et les centres
calculés avant transformation, les différences de positions avant leur usage,
puis le déplacement relatif et sa norme binary32 avant toute collision Jolt.
Une donnée non représentable déclenche `std::runtime_error` comme les refus
d'identité/dimensions existants ; elle ne devient jamais un certificat de
passage libre. La reconstruction du point de contact relatif vérifie également
son résultat fini. Les callers gardent leur politique d'échec ; aucune conversion
en retry, arrêt physique instantané ou fallback de navigation.

Les garde-fous sont des calculs privés sans état dans l'adaptateur existant.
Candidate reste une proposition ; les consommateurs de support obtiennent
uniquement un résultat géométrique, pas une autorité d'exécution. Admission et
publication restent détenues par leurs propriétaires actuels. Les valeurs
invalides n'entrent plus dans le noyau de collision. Aucun nouveau bus, mode,
backend ou propriétaire de mouvement.

La validation coûte O(1) en temps et mémoire auxiliaire, pour des vecteurs de
dimension fixe. La norme est évaluée une fois puis réutilisée dans les deux
décisions préexistantes ; aucun gain CPU/asymptotique n'est revendiqué. Création
des formes, allocations d'exceptions, requêtes Jolt, collecteurs et réclamation
conservent leurs coûts séparés. Les calculs et tolérances des requêtes valides
restent ceux du contrat antérieur.

La campagne conserve cinq catégories :

| Catégorie | Vérification par OS |
| --- | --- |
| Ancres non finies | 108 refus : deux formes, NaN/±inf, trois axes, les six positions d'arguments terrain/paire |
| Centre calculé | 12 refus sur des entrées finies dont `pieds + hauteur/2` déborde |
| Balayage calculé | 84 refus : soustraction, déplacement relatif ou norme hors binary32, trois axes et deux sens, deux formes |
| Contacts historiques | 48 géométries, 96 paires relatives, 12 contacts compacts et trois identités invalides |
| Support retenu | 72 variantes : échelle, repère, corps, lissage, concurrence ; refus navigation/paroi, révision, captures et libération sans rétention de l'ancien plan |

Seulement `studio-body-contact` pour les deux rouges, puis `studio-body-support`
pour les deux contrats `editor-body-contact` et `editor-ground-support` par OS.
Le JUnit tronque stdout des tests passants à 1 024 octets : `LastTest.log` complet
conserve les 72 lignes et `variants=72 retained=0`, sans nouvelle exécution.
Deux unités strictes/cognitives sont contrôlées ; les résultats exacts sont
retenus séparément dans les reçus. Aucun autre test natif, Java, Studio ou
benchmark sélectionné.

Pas de nouvelle campagne Memcheck Jolt : son incompatibilité AVX avec l'analyseur
installé est déjà établie dans les preuves précédentes. Ces gardes n'ajoutent
aucune rétention ; cela ne constitue pas une qualification dynamique mémoire du
backend. Aucun profil de performance ou contrôle physique d'hôte extrapolé.

Les sources, commandes et résultats sont indexés par empreinte dans
`evidence.tar.xz` / `MANIFEST.json`. `qualification.json` identifie les sources
et les reçus qualifiés. L'archive vérifiée conserve 46 760 octets ; le scratch
fermé retiré représente 1 646 289 octets Windows et 520 917 octets Linux, sans
copie de SDK/source ni retrait des builds courants. [Rétention](storage.json).
Vérification :

```text
python test/benchmarks/reports/body-query-inputs-20261028/verify.py --check-source
```

La réponse aux contacts, les mutations physiques en vol, les autres modèles et
les plages numériques extrêmes complètes restent ouvertes. Ce refus de données
ne clôt ni la physique globale ni la case composite : **128/222**, **94** ouverts.
