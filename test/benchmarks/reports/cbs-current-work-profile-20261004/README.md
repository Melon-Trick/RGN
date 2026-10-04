# CBS : attribution courante des contrôles

PLAN-001, **4 octobre 2026**, HEAD `8efaeb19`. Chaque charge admise est
attribuée à son appelant réel via source_location ; sommes exactes, sans crédit
ni lecture supplémentaire. Instrumentation isolée dans un seul objet, sources
et artefacts de production inchangés. La map est locale au thread, hors PMR ;
son stockage et son surcoût ne qualifient ni mémoire globale ni vitesse.
Pas de session imbriquée sur un même thread dans ce périmètre de preview.

## Cinq catégories retenues

1. **Admission réelle** : 24 cas sur CbsExecutionAdmission, quotas 0/1/3,
   compteur préexistant, annulation configurée/entrante, deadline, host refusant
   ou levant une exception dès le premier contrôle ou après un succès. Aucune
   unité refusée attribuée, ordre/polling conservés ; reset de preview. Un cas
   à deux threads vérifie des historiques indépendants ; 50 ledgers exacts.
2. **Quatre originaux** : deux 12 réussis, deux 24 refusés ; routes, coûts,
   arrivées, admissions, contrôles, pic scratch et sécurité exactement égaux
   aux sorties finales non instrumentées du lot masque complet. Identité des
   artefacts de référence contrôlée par SHA ; aucun timing comparé.
3. **Six variantes** : ordre, rotation/translation et corps/vitesses mixtes,
   deux directions ; champs non temporels exacts, tous au million, zéro arrivée.
   La sécurité d’agents immobiles ne démontre pas leur progression.
4. **Architecture/isolation** : port de travail commun conservé, aucun
   algorithme ni mode public ajouté. Sources facturées figées et égales à main,
   pool/PMR/quotas/objectifs inchangés, lib/runner production SHA inchangés.
   Les extractions actuelles sont regroupées par propriétaire dans le renderer
   partagé ; la donnée source garde tous les fichiers et lignes exacts.
5. **Outillage/conventions** : scope tools, 142 exécutés et trois ignorés,
   imports Java, RGN, IDE/diff vérifiés ; figure inspectée. Les anciens scopes
   CBS 11/18, coordination 35/Java/publication et benchmarks contrôlés du
   [lot intégré](../cbs-full-mask-probe-20261004/README.md) ne sont pas réannoncés
   comme une nouvelle qualification globale.

| Scène | Admissions | Comparaisons d’index | Part du budget |
| --- | ---: | ---: | ---: |
| catalog-12-volume-False | 907 | 215486 | 29.98 % |
| catalog-12-volume-True | 53 | 73974 | 43.76 % |
| catalog-24-volume-False | 354 | 301394 | 30.14 % |
| catalog-24-volume-True | 187 | 473973 | 47.40 % |
| catalog-24-volume-False-mixed | 546 | 146165 | 14.62 % |
| catalog-24-volume-False-order | 355 | 307290 | 30.73 % |
| catalog-24-volume-False-transform | 350 | 321277 | 32.13 % |
| catalog-24-volume-True-mixed | 424 | 231138 | 23.11 % |
| catalog-24-volume-True-order | 201 | 458257 | 45.83 % |
| catalog-24-volume-True-transform | 216 | 450781 | 45.08 % |

Ces contrôles proviennent de ReservationTrajectoryIndex::compare, ligne 196 :
visites internes, rejets temporels/spatiaux et feuilles continues. Ils passent
à **301 394 / 473 973**, soit **30,14 % / 47,40 %**, sur les originaux 24.
Les builders, recherches de segments et enrichissements sont distincts dans
les données. Il s’agit de travail facturé, pas de coût CPU par catégorie.
Les anciennes parts 28,37 %/47,15 % décrivent le HEAD historique 6413051a.

![Charges mesurées et admissions](work-charges.png)

Bleu : certificats/index/enrichissement ; violet : contraintes/temps ; orange :
cache relatif ; gris : bornes/minima/sélection/cache de coût ; vert : autres
contrôles. Barres inférieures : vert arrivé, rouge refus au quota, axes communs.
La transformation géométrique ne certifie pas l’invariance du catalogue discret.

Prochaine expérience : comparer la sélection de subdivision par durée temporelle
à celle par nombre de segments sous contrat explicite, avec kernel partagé,
oracle continu inchangé, budgets d’origine et régression exhaustive. Aucun gain
ni résultat de cette expérience n’est présumé. PLAN-001 et ARCH-001 restent ouverts.

Linux x86_64 Clang 22.1.8 Release/libstdc++13, JDK25, CPU ; mêmes options et
WSL c738208ce6e18a2b83eb3d1b52e892d73479ad5f. Physique hôte not_simulated.
Rejouer les producteurs sur 8efaeb19, réutiliser le build configuré et les
scènes finales retenues. [evidence.zip](evidence.zip) : **97 entrées**,
**1171822 octets**, SHA-256 `cf38bba5afc465800e8418729893b602da12dbc3faf56a35868a1460ecf87829` ; ZIP relu.
[Manifest](manifest.json), [mesures](measurements.json), [gardes](guards.json).
