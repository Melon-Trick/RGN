# Observations de conflits déjà payées avant admission CBS

PLAN-001 / ARCH-001, **7 octobre 2026**, production `78fc4abe` inchangée.
Le mode public reste exact par défaut ;cette observation privée n'active aucun guidage.

## Résultat et décision

Sur les trois retours24 refusés, aucune préparation à résultat présent et options
inchangées n'a observé toutes les276 paires physiques :154/192/192 nœuds éligibles,
couvertures moyennes68,81%/62,40%/62,40%. Ce sont des moyennes pondérées de paires,
pas une complétude minimale de chaque nœud. Les consultations du matcher portent
aussi sur d'autres routes/départs :elles ne deviennent pas les conflits du nœud.
Une normalisation modifiant les options invalide toute la capture.

On ne peut donc utiliser ce compteur comme une distance exacte à la solution,
un nombre complet de conflits, une estimation non biaisée, un certificat de
cardinalité ou une permission de relire la géométrie gratuitement. Les lectures
retournées valides fournissent un intervalle du nombre de paires conflictuelles
actuelles :[conflits observés, conflits observés+paires inconnues], sous snapshot
immuable et oracle complet. Cet intervalle ne borne pas le coût futur.
Prochaine action :comparer en essais privés les préférences basse/haute/milieu
de cet intervalle au coût guidé, avec le même facteur1,25 et les mêmes quotas,
avant tout changement de production. Garder unknown/normalisation/interruptions
explicites et séparer la donnée, la préférence et le moteur. Aucun progrès universel.

## Architecture et cinq catégories

1. Contrat de valeur et observateur emprunté synchrone/noexcept :capture locale,
   copies d'options, aucune rétention de spans ni singleton. Deux matrices de
   mots et6224 octets de capture sur stack ;aucun PMR natif supplémentaire.
   Capacité128 :au-delà, observation unsupported et comportement natif inchangé.
   Neuf dimensions0/1/2/3/12/24/64/128/129, symétrie, doublons, identités différentes,
   contradictions, indices invalides, changement d'options et destruction partielle.
2. Orchestration séparée et protocole conservé :un appel original par lecture,
   même booléen ou témoin optionnel, même exception, observer absent sans callback,
   deux threads/observateurs isolés. Dix appels de protocole par thread.384 graphes
   appariés/768 recherches/196608 combinaisons de référence :trois échelles,
   exact et borné, mêmes résultats/options/travail/admissions observer off/on.
3. Clang/GCC Linux, GCC13 Windows et ASan/UBSan passent avec NDEBUG et warnings
   stricts. Revue de l'unité native réellement compilée et des headers privés,
   complexité maximale11, seuil17 inchangé. Premier refus du témoin optionnel
   et première liste de dimensions mal typée conservés avec leurs producteurs.
4. Dix catalogues physiques bornés1,25, deux12 et huit24, ordre/repère/corps/sens :
   tous les champs non temporels exactement égaux à la production, oracles de
   corps balayés passants. Sept arrivées sur dix, trois retours toujours refusés.
   Aucun résultat incohérent ni indice invalide observé dans cette campagne.
5. Source64, bibliothèque et headless de production protégés par SHA :aucune
   mutation. Les preuves CBS15/Recast18/coordination36/Java/publication,49 replays,
   Windows/launcher et timings du [lot public](../cbs-bounded-public-20261007/README.md)
   sont conservées par cette identité, sans répéter des campagnes inchangées.
   L'instrumentation a du CPU, de la stack et de l'I/O privés :ses mesures de
   temps et de mémoire totale ne sont pas qualifiées. Elle n'est pas publiée
   dans l'ABI/Java/Studio. I/O après libération du verrou des participants.

## Mesures

Présent =domain.prepare a retourné une valeur, avant validation/admission/dédup.
Éligible =options finales identiques, capacité supportée, résultats cohérents ;
cela ne certifie ni floor admissible ni faisabilité. Les préfixes interrompus
et noPath sont archivés séparément. Complète =toutes les paires actuelles observées.

| Catalogue | Nœuds éligibles | Paires connues / possibles | Nœuds complets | Options changées |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 67 | 71.96% | 13 | 0 |
| catalog-12-volume-True | 65 | 71.86% | 1 | 2 |
| catalog-24-volume-False | 142 | 75.27% | 6 | 4 |
| catalog-24-volume-True | 154 | 68.81% | 0 | 3 |
| catalog-24-volume-False-mixed | 113 | 81.45% | 8 | 2 |
| catalog-24-volume-False-order | 123 | 78.27% | 10 | 5 |
| catalog-24-volume-False-transform | 124 | 77.21% | 8 | 3 |
| catalog-24-volume-True-mixed | 93 | 80.75% | 6 | 2 |
| catalog-24-volume-True-order | 192 | 62.40% | 0 | 3 |
| catalog-24-volume-True-transform | 192 | 62.40% | 0 | 3 |

## Intégrité et reproduction

`evidence.zip` conserve les six fichiers privés, dont le contexte et l'unité native,
les originaux, producteurs, fixtures, commandes, logs, sources SHA, scènes/reports
et refus. `manifest.json` donne le SHA de chaque entrée et de l'archive ;CRC/SHA
relus sous Linux puis Windows. Rapports live sous Linux `/tmp`, artefacts complétés
copiés dans le dépôt. Aucun quota ni threshold modifié, aucun ticket clôturé.
