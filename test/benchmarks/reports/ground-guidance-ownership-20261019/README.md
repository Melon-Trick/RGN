# Guidance Ground — déclenchement et propriété du routage

Diagnostic du **19 octobre 2026**, PLAN-001/ARCH-001, référence `8eee6efb`.
Les neuf grands refus locaux restent ouverts. Ce lot ne livre aucun changement
de comportement, de mode, d'ABI, de défaut ou de budget.

## Résultats et cause commune

Après l'allègement des observations, les trois contre-flux64 acceptent leur
placement sous2Mio. Six replays Linux activent explicitement la guidance,
seule ou avec finalisation au repos : allers, retours et ordre mélangé. Même
géométrie, corps, ordres et plafonds que les scènes conservées ; 1800pas
d'observation après alerte. Chaque sweep audité est sûr, tous les verdicts
natifs restent `failed` et les premières alertes sont conservées.

| Variante | Guidance seule : arrivées/fins observées | Avec finalisation : arrivées/fins |
| --- | --- | --- |
| Aller | 26 / 46 | 26 / 64 |
| Retour | 15 / 23 | 15 / 23 |
| Mélange | 21 / 28 | 21 / 28 |

« Fin observée » signifie ici `parked && arrived` et vitesse/accélération
exactement nulles dans le producteur natif ; tous ces endpoints sont aussi
vérifiés dans les régions originales. Cela n'efface pas une alerte préalable
et ne constitue pas un succès du groupe.

L'aller ne satisfait jamais la condition complète de guidance : il termine avec
18membres actifs bloqués, tous déjà dans la région originale, donc aucun détour
extérieur demandé. La permission indépendante de finalisation peut alors publier
18endpoints, après145pas de prévision et33frames de freinage, pic échantillonné
36912octets ; les64membres finissent au repos, verdict failed conservé.

Le retour et le mélange satisfont la condition au pas1074 et1120 : respectivement
41actifs bloqués/23fixes et39actifs bloqués/25fixes. La guidance est appelée à
l'update suivant, puis refuse **invalidRequest avant tout freinage**, sans
crédit géométrique ou mémoire de préparation consommé.

Leur configuration de routage source demande `useFineGraph=true`. L'adaptateur
de guidance réutilise `ActorDefinition::incremental`, alors que son graphe de
visibilité est indépendant de la capture fine du provider. Son contrat natif
exige `useFineGraph=false`. Refuser est conforme au contrat actuel ; ignorer
silencieusement le choix source serait une régression de configuration.
Le couplage entre ces deux propriétaires empêche de demander « trajet fin,
guidance sur son propre graphe » dans cette composition Studio.

## Ablation isolée, exclue du produit

Une copie privée remplace un seul objet Studio. Le relink sans modification
reproduit d'abord le reporter de référence par SHA-256. Ensuite, uniquement pour
la guidance, la copie cesse de refuser le flag source et fournit false à son
propre routeur. Les trajets initiaux gardent leurs graphes fins, tous les quotas
numériques, algorithmes et backends restent ceux de la source. Cette surcharge
viole l'ancien contrat de configuration : elle n'est **pas intégrée** et aucun
override caché n'est laissé dans le dépôt produit.

Six essais privés donnent :

| Variante | Guidance seule : arrivées/fins | Avec finalisation : arrivées/fins |
| --- | --- | --- |
| Aller | 26 / 46 | 26 / 64 |
| Retour | 15 / 44 | 15 / 44 |
| Mélange | 21 / 43 | 21 / 43 |

Le retour publie41plans après18pas de prévision/13frames de freinage,
pic échantillonné271992octets ; le mélange publie39plans après5pas/3frames,
pic263228octets. Tous les sweeps restent sûrs, aucune arrivée individuelle
antérieure perdue. Les fins restent partielles ; les verdicts restent failed.
Ce résultat justifie de séparer les réglages, pas de déclarer la coordination
des membres mobiles résolue.

## Quatre catégories de validation

1. **Contrats existants.** Quatre contrats par plateforme Windows/Linux passent :
   guidance native, guidance Studio, finalisation et préparation publique.
   Ils gardent le refus du graphe fin avant freinage, le contrôle des requêtes
   pondérées/cinématiques, des corps mobiles non stationnaires, des ledgers,
   annulations et révisions. `arrival-storage` cinq contrats Linux passe aussi.
2. **Composition configurée.** Six vrais replays Linux, permissions enregistrées,
   64routes préparées et sweep sûr dans chaque cas, plafonds inchangés. Les
   données concernent une géométrie et trois ordres ; ce n'est pas trois cartes.
   Les autres six grands cas refusés au placement ne sont pas rejoués par ce lot.
3. **Observation sans effet.** Un reporter privé ne fait que lire les snapshots
   de progression après chaque pas du même `RunExecution`. Trois replays,
   1801observations par cas, tous faits natifs hors durées identiques bit à bit
   aux contrôles. Le relink initial inchangé et les sources exactes sont gardés.
4. **Causalité et limites.** Six ablations d'un seul objet, audits continus et
   conservation des succès individuels ; aucun override intégré. Douze audits
   vérifient la position finale des membres terminaux dans leurs régions.
   Le noyau Linux garde le SHA de H ; aucune nouvelle suite Java/FFM, campagne
   benchmark ou flamme CPU annoncée. Les preuves antérieures restent datées.

![Progression et déclenchement](readiness.png)

Vert : arrivés/garés ; orange/gris : classification `stalled`/`progressing` des
actifs par leur moniteur, pas une mesure de vitesse. Pointillés : première
tentative, refusée ici avant freinage. Même échelle0–64 et0–30s sur les trois
panneaux. Figure générée depuis les sorties natives puis inspectée ; elle
montre la composition publiée avec guidance seule, pas l'ablation privée.

## Prochaine correction et garanties à conserver

Séparer explicitement les réglages du graphe de guidance de la capture fine du
provider. L'utilisateur doit pouvoir conserver son trajet fin et choisir le
routage de guidance, sans override ni changement de plafonds. Omission : garder
le comportement existant ; réglages explicites : défauts générés, persistance,
snapshot, contrôles Studio et rapport du choix réel. Réutiliser les contrats
natifs C++/C/Java existants qui acceptent déjà des réglages par requête de
guidance ; ne pas recopier d'algorithme ou modifier l'ABI pour un réglage Studio.
Puis traiter les dépendances des membres encore mobiles, sous certificats,
permissions et réussites individuelles conservés. Aucun progrès universel prouvé.

Les entrées, sorties, commandes, sources de l'observateur et de l'ablation
restent dans `evidence.tar.xz`, relu par membre avec taille/SHA-256. Les binaires
privés restent des références locales, hors sources produit.
