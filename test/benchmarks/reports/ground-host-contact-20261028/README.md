# Ground : repos possédé par l’hôte physique

KIN-001 / ARCH-001, campagne commencée le 28 octobre 2026 UTC et poursuivie
le 29 octobre à Paris. Base `e246df598f0a568c889629271535ddb8d6192d5f`.

Le premier témoin à demi-échelle reste en suivi pendant 2 048 pas alors que
la commande vaut zéro et que le corps est dans le rayon final. Sa vitesse
résiduelle vaut environ 1,72e-6 m/s. L’hôte Lab interdit le sommeil et son
`AddForce` réactive le corps, réinitialisant le timer même pour un objectif nul.
La [source Jolt](https://github.com/jrouwe/JoltPhysics/blob/master/Jolt/Physics/Body/BodyInterface.cpp)
porte cette sémantique d’activation ; l’implémentation vendue est conservée.

`PhysicsWorld::allowSleeping(bool)` donne désormais une permission explicite,
synchrone, entre les pas. Elle refuse un corps absent et ne l’arrête pas.
L’initialisation historique conserve le sommeil interdit. Une cible nulle
applique encore la même force de freinage bornée au corps actif, sans renouveler
son activation. Une cible non nulle le réveille ; Jolt possède toujours les
contacts et le sommeil. Ni pose, ni vitesse, ni dérivée n’est arrondie ou forcée
à zéro par le test ou l’adaptateur. Aucun epsilon, budget ou défaut du SDK changé.

Précision de contrat : la fin de segment du SDK contrôle les dérivées de la
**commande**, et non l’égalité à zéro de l’accélération rétro-différenciée de
l’hôte. Le premier tick de vitesse nulle peut donc encore avoir une accélération
observée non nulle. Le test garde cette observation, puis vérifie le repos
stationnaire et ses deux dérivées nulles après le maintien physique.
Les deux premières assertions expérimentales trop fortes (accélération nulle
immédiate et corps forcément déjà inactif à l’arrivée) sont conservées, exclues
de la qualification ; elles n’ont causé aucune modification du noyau.

Les six unités terrain/scénario/obstacle/hôte sont maintenant possédées par
`rgn_lab_world`. LabRunner et le contrat Ground composent la même implémentation,
sans copie de physique ou de navigation. Les cinq contrats restent ceux de
Native Engine : demande explicite, route/plan privés, certificats et admission
natifs ; seul `PhysicsWorld::step` avance le corps réel, puis l’hôte observe.
Une nouvelle destination utilise le même corps au repos, sans reset.
`active` rapporte l’état Jolt et `terrainContacts` compte les manifolds ajoutés ;
ce compteur n’est ni une normale de support ni un état grounded inventé.

| Catégorie ciblée | Windows final |
| --- | --- |
| Permission | Deux refus avant initialisation ; permission explicite sans arrêt immédiat |
| Parcours Ground plats | 24 arrivées : trois échelles × deux axes × deux sens × aller/retour demandé |
| Repos réel | 768 observations de maintien ; vitesse et accélération finales nulles, corps endormi |
| Réveil et provenance | 12 retours depuis le même corps endormi ; position/vitesse/accélération réelles, contacts terrain et obstacle distant séparé |
| Consommateur historique | Seul `procedural_hills` : frames, géométrie et entrée identiques ; résumé identique hors deux horloges |

Windows : deux seuls CTests passent, 16 216 observations Ground. Cinq des six
objets déplacés sont identiques à la référence ; seul l’hôte physique change.
Aucun test Java/Studio, autre scénario Lab ou benchmark sélectionné.
Linux : les mêmes deux CTests passent, avec 16216 observations et
24 arrivées. Les deux unités passent la revue stricte finale et le contrôle
cognitif. Le premier diagnostic d’include absent est conservé ; l’include
explicite ajouté ne change aucun octet préprocessé avec les flags GCC du build.
La version finale Windows est recompilée/rejouée ; Linux conserve donc son replay
physique avec cette preuve d’identité et la revue finale, sans le répéter.
Le garde CMake est vérifié ON/OFF sur le module réel, avec dépendances de graphe
factices : le contrat Ground n’est enregistré qu’avec Ground, le monde partagé
et LabRunner restent présents. Ce contrôle de graphe ne qualifie pas un SDK
complet construit avec Ground désactivé. La configuration réelle Linux restaure
sa racine de sortie ; les longues attentes de métadonnées montées (632,7 puis
557,6 s de configuration) ne sont pas des mesures de performance du solveur.
La nouvelle racine CMake `RGN_LAB_TEST_OUTPUT_ROOT` possède les sorties ; elle
conserve les chemins historiques par défaut et permet `/tmp` pour WSL.

![Repos physique et obstacle encore bloqué](physical-host.png)

À gauche : la courbe orange garde la vitesse résiduelle avec sommeil interdit ;
la verte atteint le repos quand l’hôte le permet. Échelle verticale symlog,
linéaire sous 1e-8 m/s, sans modifier les observations. À droite : le corps
s’arrête avant le coin de la boîte partagée ; la croix de droite est le but
non atteint. Coordonnées normalisées par l’échelle, axes XY identiques.

## Limites qui restent ouvertes

Le témoin avec boîte bâtie ne termine pas au plafond original : près du coin,
la commande devient presque verticale, les déplacements horizontaux s’annulent
et le corps ne progresse plus. Sa cause générique reste à isoler entre guidage,
support baked, observations et intégration sous gravité. Il est conservé dans
le même exécutable via `--barrier` (environnement MinGW du build sous Windows),
retourne un échec et n’est pas inclus dans
le CTest plat passant. Ce n’est ni un obstacle résolu ni un refus typé du SDK.

Les mesures Windows montrent aussi jusqu’à 1,001263 fois la limite de
l’accélération observée à demi-échelle. Le servo borne sa force propre ; gravité
et contacts contribuent à l’accélération nette. Aucun seuil n’est élargi pour
transformer cela en conformité V/A/J. Ces parcours qualifient contacts/arrivée/
repos/réveil dans ce périmètre, pas les enveloppes physiques strictes, les
mutations en vol, les autres corps/modèles ou les actions arbitraires.
Pas de nouveau Memcheck Jolt (incompatibilité AVX déjà retenue), ni de gain CPU
revendiqué. La case composite reste ouverte : **128/222**, **94 ouverts**.

Le premier replay a remplacé les cinq sorties générées préexistantes du cas
`procedural_hills` du 25 octobre ; leur contenu brut antérieur n’a pas été
préservé par cette campagne. La nouvelle référence e246 et ses sorties sont
conservées et comparées. Ne pas revendiquer la fidélité brute de ces anciens
fichiers ni une qualification historique globale.

## Preuves et rétention

`evidence.tar.xz` contient 262 fichiers indexés par SHA-256 : sources des essais,
recevables rouge/vert, traces Windows/Linux, revue initiale et finale et identité
préprocessée. L’archive vérifiée pèse 1 445 244 octets. La figure a été inspectée.

26 231 509 octets Windows de scratchs fermés, sorties copiées et six objets
supersédés sont retirés après comparaison à l’archive. Les deux sous-dossiers
objets devenus vides sont retirés. Les scratchs WSL sont archivés avant leur
retrait dans le même processus ; aucun build courant ni ancien worktree de
référence n’est supprimé. Une seule [référence active](retained-reference.json)
conserve le binaire final Windows de 13 059 270 octets et son témoin de coin,
sans copie de SDK/sources, jusqu’à correction de cette limite. Voir
[stockage](storage.json) et [graphe des anciens objets](stale-objects-retirement.json).
L’erreur de lancement auxiliaire sans environnement MinGW est conservée comme
échec d’outillage, distincte du véritable témoin physique rouge.

```text
python test/benchmarks/reports/ground-host-contact-20261028/verify.py --check-source
```
