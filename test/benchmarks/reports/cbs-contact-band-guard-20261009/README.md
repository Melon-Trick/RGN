# Bande de contact : préparer seulement une sonde accessible

9 octobre 2026, PLAN-001 / ARCH-001, GCC 13 Windows Release.
Référence de comportement : propagation fermée du
[lot précédent](../cbs-closed-departure-20261009/README.md).

`ReservationContactBand` préparait deux curseurs géométriques dès que tous les
bits du bloc n’étaient pas connus. Pourtant les ticks clairs déjà certifiés
pouvaient couper les deux directions, laissant des ticks inconnus inaccessibles.
La boucle ne pouvait alors produire aucun bit, après avoir payé cette préparation.

Une admission pure du scan vérifie maintenant si un tick inconnu est accessible
à travers la composante positive du témoin. Sinon elle retourne le même zéro
avant la géométrie. Elle ne publie aucune nouvelle preuve de clearance et ne
change ni oracle, ni cache, ni remplacement, ni capacité. Le calcul reste dans
le kernel partagé de coordination ; aucun fichier/package natif ou mode ajouté,
aucun scratch conservé. L’ancien calcul de masque complet devenu inutile est retiré.
Le contrat `ReservationContactEnrichment` et son propriétaire restent identiques.

## Quatre catégories validées

1. Rouge/vert GCC strict : **19683 états** de bits, trois positions de témoin
   et trois échelles. Un parcours de graphe indépendant trouve les inconnus
   accessibles ; **8286** états doivent éviter toute admission géométrique.
   Les autres conservent leur première admission et son refus typé. Les anciens
   tests physiques gardent leur oracle continu, les blocs 0/63/64/128,
   ordre/permutation, départ commun, rayons/échelles et enrichissement optionnel.
   Clang 22 ASan/UBSan passent. La fixture est découpée sans changer ses cas ni
   ses vérifications ; revue de complexité au seuil **17**, sans suppression.
2. Profil final `cbs-scale` : **25/25**, CBS, anciens consommateurs Studio et
   Recast. Profil coordination : **41/41 natifs**. Son lancement Java sandbox
   était refusé au verrou Gradle ; la reprise et la
   [correction de propriété Java](../java-cbs-transport-20261009/README.md)
   donnent bindings7/7, imports, ABI, FFM, Javadoc, Spotless et publication locale.
3. Deux corpus de **3456 cas**, **103680 valeurs** comparées : coûts, statuts,
   admissions et pics exactement identiques ; le travail ne peut qu’être égal
   ou inférieur. Corpus classique : 74 cas diminués, **1124615 → 1124315**.
   EES : 10 cas diminués, **1139920 → 1139880**. Aucune hausse admise, aucun
   optimum, budget, seuil ou ancienne fixture changé.
4. **20 grands replays** au facteur1,25 : dix bornés et dix EES, huit catalogues
   à24 et deux à12 par mode. Les 200 métriques sont comparées : résultats,
   coûts, admissions, pics et autres valeurs hors travail exactement conservés.
   Travail diminué sur trois cas, jamais augmenté. Source/config/caps inchangés,
   sécurité balayée et sorties vides sur les refus vérifiées. Figure inspectée.

## Résultat physique et limites

| Mode / cas modifié | Travail avant | Travail après |
| --- | ---: | ---: |
| Borné ·24 aller standard | 935477 | 935443 |
| EES ·24 aller standard | 850465 | 850448 |
| EES ·24 aller ordre inversé | 955445 | 955411 |

Le borné conserve **10/10 arrivées**. EES conserve **7/10** : les retours24
standard, ordre et repère restent au million, sans sortie partielle.
Cette économie locale ne corrige donc pas le guidage EES. Les
[mesures de partitions](../cbs-cache-effects-20261009/README.md) restent utiles
pour la suite ; les refus du différé et des priorités retenues restent conservés.

![Retours natifs avant et après](large-returns.png)

Pas de qualification CPU ou mémoire processus ; seuls les comptes de travail
et le PMR natifs sont comparés. Le nouveau calcul ne consomme pas de stockage
retenu. L’exact large, la GUI interactive, les capacités hors corpus et l’audit
global restent ouverts. Les replays ne constituent pas une simulation complète
de physique hôte. Aucun ticket clos.

## Preuves et reproduction

`receipt.json`, les logs rouge/vert et sanitizer, `cbs/` et `coordination/`
conservent les périmètres exécutés. Le refus initial du contrôle de complexité
est conservé ; la fixture finale respecte le même seuil. `initial-auditor.log`
conserve une erreur du producteur qui classait le travail comme une valeur
fonctionnelle à égalité ; le garde final admet uniquement ses diminutions,
sans changement de cap ni admission d’une hausse.
`large-measurements.json` contient les résultats, caps, sources et empreintes
des rapports bruts sous `build/cbs-contact-band-guard-20261009`.

Pour éviter deux nouvelles copies de 3456 lignes, `corpus-aliases.json` pointe
les CSV de référence retenus et `corpus-work-deltas.json` conserve les 84 lignes
modifiées. Leur application reconstruit exactement toutes les valeurs des
CSV courants ; leurs empreintes complètes sont enregistrées. Les fichiers
complets de validation restent sous `build/`, sans suppression de référence.

Restaurer les producteurs sous `build/cbs-contact-band-guard-20261009`, le header
de référence sous `reference/rgn/planning/coordination/`, puis exécuter
`red_green.py`, les profils `development.py`, `compare_corpus.py` et les
20 replays historiques avec le producteur partagé. `retain_report.py` vérifie
les métriques et produit les deltas ; `render.py` utilise le renderer CBS existant.
