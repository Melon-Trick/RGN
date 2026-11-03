# Ground : origine du repère et réserve de séparation

3 novembre 2026 — ARCH-001 / KIN-001 / REG-002, après `1a3bef31f`.
Le témoin à quatre agents du [mérite temporel](../ground-temporal-merit-20261103/README.md)
est sensible à la translation, pas uniquement à la rotation. Aucun blocage n'est
déclaré résolu ici. Les neuf grands refus et le compteur128/222 restent ouverts.

## Changements et propriété

Le seul changement de production nomme les deux constantes techniques historiques
de `motion/constraints/separation_rounding.h` et précise leur contrat : magnitudes
absolues dans le monde, réserve positive près de l'origine, infini conservateur,
aucune garantie de progrès indépendante du repère. La formule et son ordre
d'opérations restent identiques. Ce sont les coefficients du certificat numérique
existant, pas de nouveaux réglages physiques ou des défauts utilisateur.

Le helper pur appartient aux contraintes de mouvement et reste partagé par
sélection réciproque, prévisions et guidage. O(1) temps et stockage, sans callback,
allocation ou état retenu ; aucun gain de performance revendiqué. Il ne prépare
ni n'admet un mouvement et n'acquiert aucune autorité d'exécution. Les propriétaires
existants conservent leurs certificats, budgets et publication. Aucun mode, API,
ABI, retry, budget ou fenêtre de progression ne change.

## Huit variations, deux OS

Les entrées générées sous Windows sont rejouées octet pour octet sous Linux.
Les huit sorties natives sont identiques entre OS hors métriques CPU ; les16
audits indépendants de balayage corporel passent, y compris pour les refus.
Ces audits ne prouvent ni progression universelle ni faisabilité globale.

| Variation du témoin | Arrivées | Pas | Navigation |
| --- | ---: | ---: | --- |
| Rotation90°, aucune translation | 4/4 | 869 | succeeded |
| Translation(48,−24,0) | 0/4 | 468 | failed |
| Rotation180°, aucune translation | 4/4 | 869 | succeeded |
| Translation(48,0,0) | 0/4 | 470 | failed |
| Translation(0,−24,0) | 0/4 | 468 | failed |
| Translation(0,0,10) | 0/4 | 470 | failed |
| Translation(1,1,0) | 0/4 | 466 | failed |
| Translation(64,32,0) | 0/4 | 470 | failed |

L'identité réussie869 et le quart-de-tour **avec translation** refusé466 sont les
références antérieures conservées, pas deux nouvelles variations. Les échecs
ci-dessus sont des refus du moniteur de progression, sans collision ni épuisement
du budget observés. Le code de sortie du reporter distingue aussi la qualification
globale du rapport : voir `navigation`, les faits natifs et les audits, pas seulement
le code du processus.

![Trajectoires natives et comparaison des repères](origin.png)

Zoom XY commun, en mètres ; vert : arrivé, rouge : agent ayant déclenché le refus,
orange : autre participant. Les disques montrent les corps finaux dans le zoom.
Les horizons sont ceux des rapports natifs, donc différents ; aucune physique
hôte externe n'est qualifiée par cette figure inspectée.

## Ce qui est établi, et ce qui ne l'est pas

Pour Z+10, les routes XY sont exactement celles de l'identité et les poses XY
observées restent identiques jusqu'au pas391 inclus ; première divergence392.
Au pas391, la règle appliquée aux seules positions observées donne :

| Repère | Norme maximale observée | Réserve calculée |
| --- | ---: | ---: |
| Identité | 0,6919141411781311 | 0,000003814697265625 |
| Z+10 | 10,510887145996094 | 0,00004009585245512426 |

Les prévisions emploient aussi les points futurs et deux fois cette réserve,
avec leur allocation d'erreur d'intégration distincte. Le tableau n'est donc pas
leur rayon exact, ni une preuve que cette seule réserve cause le blocage.
La trace temporaire des choix ordinaires/paires préserve les sorties hors CPU ;
le fichier instrumenté a été restauré, réellement recompilé et rejoué à l'identique.
Aucune instrumentation de diagnostic n'est intégrée.

Suite concrète : examiner la composition des candidats et de l'admission près du
contact avec la réserve effectivement certifiée. Ne pas réduire les marges,
allonger le moniteur, modifier l'intégration ou introduire une politique de
manœuvre implicite pour faire passer ces données. Le certificat de sûreté local
ne prouve pas l'arrivée ; aucun défaut CBS, impossibilité globale ou correctif
générique n'est établi par ce diagnostic.

## Validation ciblée et provenance

Les huit objets de production SDK dépendant du header, effectivement recompilés
sur chaque OS, sont identiques octet pour octet avant/après. Neuf objets au total
ont été recompilés, dont l'ancien test de guidage ; quatre consommateurs de test
optionnels découverts dans les dépendances ne l'ont pas été et ne sont pas qualifiés.
Le test de guidage a ensuite été corrigé dans un commit séparé, sans code SDK.
Le premier relevé Linux ne prouvait aucune recompilation ; il est conservé, puis
remplacé par le relevé fondé sur le vrai `build.log`, pas présenté comme un passage.

Les cinq seuls CTests finaux passent sur chaque OS : `physical-avoidance`,
`intent-forecast-replacement`, `stationary-ground-guidance`,
`configuration-contract`, `numeric-default-baseline`. Les deux premières
campagnes avaient deux échecs hérités ; leurs logs restent conservés et leurs
corrections sont qualifiées séparément : [initialiseur ABI](../receipt-numeric-baseline-20261103/README.md)
et [portée de norme](../guidance-center-range-20261103/README.md).
Les replays finaux identité869/translation468 restent identiques aux références
hors CPU. Format du header vérifié. Aucun passage Java, campagne globale,
nouveau benchmark ou gain CPU n'est revendiqué pour ce lot.

## Preuves et disque

`evidence.zip` conserve sources, recettes, rapports, traces, logs rouges/verts et
empreintes d'objets ; `manifest.json` authentifie chaque entrée. Le conteneur
intermédiaire est développé dans cette archive, sans deuxième copie compressée.
Les arbres SDK configurés sont réutilisés, sans copies de binaires ou d'objets.

L'estimation initiale de scratch32MiB a été dépassée :49 423 336octets observés
après la copie des rapports Linux. Ce dépassement est conservé dans
`storage-variance.json`. Les données closes ont été compactées et vérifiées :
47 191 000octets bruts vers1 758 409octets. `retirement.json` consigne le retrait
final du seul scratch possédé, après vérification de l'archive. Aucun budget
de navigation n'a été augmenté.

Vérification des preuves et des sources courantes :

```text
python -B -X utf8 test/benchmarks/reports/ground-frame-diagnosis-20261103/verify.py --current
```

`--audit` rejoue uniquement les16 audits indépendants des captures archivées,
sans compilation ni simulation supplémentaire.
