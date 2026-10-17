# Ground — contrats d’arrivée et essai intérieur rejeté

17 octobre 2026. Référence `c0d587df0054e877231b68f696ec2a70c0875d5c`.
Lot de diagnostic PLAN-001/ARCH-001. **Aucun correctif de production livré** :
le noyau, les paramètres, l’ABI 1.128 et les comportements Studio sont conservés.
Les six anciens flux lents à quatre et les grands refus Ground restent ouverts.

## Contrat conservé et diagnostic reproductible

Une cible de requête Ground peut être projetée sur le navmesh. La tolérance
du suivi ordinaire s’applique à l’extrémité du chemin ; elle ne crée pas
implicitement une boule 3D au point saisi avant projection. Les places de
formation et les sous-régions de placement ont leurs propres contrats de
contenance : ce lot les conserve.

`crowd_arrival_region.py --exact-targets --smoothing-mode 1` sait reproduire les
buts ponctuels distincts. Il garde les régions initiales **avant** répartition,
comme `crowd_matrix.py --separate-targets`, puis audite les corps balayés,
les paramètres consommés et les courbes. Les six entrées lentes historiques
sont identiques, sauf leur nom d’affichage. Trois dynamiques, deux poses et
trois ordres donnent 18 cas. Le reporter Linux gelé passe **12/18**, avec
60 arrivées ; les six variantes lentes restent à **2/4**. Les 18 audits
corporels passent. Aucun quota, rayon, seuil ou but n’est agrandi.

L’étude initiale avait appliqué une exigence supplémentaire : rester dans
chaque petite boule centrée sur le nouveau but non projeté. Cette hypothèse
ne décrit pas le contrat ordinaire ci-dessus. Ses résultats et leur première
interprétation sont conservés séparément ; ils ne déclassent pas les anciens
passages comme de faux succès. Elle demanderait un contrat explicite distinct.

## Pourquoi l’essai a été rejeté

L’adaptateur expérimental retranchait systématiquement le déplacement de
projection au rayon exécuté. Son helper pur vérifiait la contenance en double
précision, arrondissait vers zéro et refusait sans boule intérieure positive.
Les 126 projections du test isolé, six gardes ciblés et 18 nouveaux cas
ponctuels passaient sur Windows/Linux ; les 18 paires de traces étaient exactes.
Cela ne suffisait pas à autoriser son intégration.

La campagne Windows élargie a terminé **136 des 151 contrats sélectionnés** :
**117 passages, 19 échecs**. Elle a été interrompue explicitement après rejet
de l’essai ; les 15 autres ne sont pas qualifiés. Les échecs touchent notamment
intentions, incrémental, campagnes, actions/corpus, rapports, mur et lissage 2.
Le graphe Java n’a pas été exécuté dans cette campagne interrompue.

Trois anciens cas à seize en lissage 2, transformés et sous trois ordres,
passent de 16 à 15 arrivées. Contrôle Linux avec mêmes entrées,
compilateur et options : **3/3 références passent, 3/3 essais échouent**.
L’agent bloqué finit à 5,224 m du but, pour une tolérance configurée de 5 m
et un rayon intérieur exécuté d’environ 4,8 m. Les corps restent sûrs ;
la progression régresse. Cela confirme une réduction trop conservatrice,
pas une raison de modifier la fixture ou d’augmenter son budget.

![Même carte et mêmes axes : 16 arrivées sur la référence, 15 sur l’essai rejeté.](rejected-sixteen.png)

Le témoin ponctuel illustre l’hypothèse géométrique : déplacement vertical
~0,2 m, tolérance configurée 0,25 m, rayon intérieur ~0,05 m. Sa distance au
point saisi passe de 0,315 à 0,206 m, sans constituer une qualification produit.
La boule violette est centrée au point saisi ; le disque turquoise montre
le rayon exécuté au point projeté ; la croix est la dernière position native.
Les deux vues utilisent la même échelle. Ce n’est pas une mesure de gain CPU.

![Comparaison géométrique d’une hypothèse rejetée, sans nouveau contrat implicite.](arrival-projection.png)

Les sources et deux patches restent dans les archives, avec leurs variantes
distinguées : celle reconstruite pour le build Windows élargi et celle préparée
ensuite, non intégralement qualifiée, qui ajoutait la préservation du zéro/héritage.
Les sources de production ont été rétablies ; le helper et son test devenus
inutiles sont retirés du code compilé. Aucun repli, réglage caché ou code mort livré.

## Revue et suite concrète

La sécurité locale et l’arrivée sont des obligations distinctes. Une étude
primaire combine évitement réactif et MAPF limité à des sous-groupes pour traiter
les blocages ; ses résultats ne prouvent rien sur notre implémentation.
[Dergachev et Yakovlev, CASE 2021](https://arxiv.org/abs/2107.00246).

Dans le mode de prévision `stopping` explicitement choisi par ces fixtures,
`requiresStoppingArrival` et `waitingOutside` ne couplent que
des destinations exactement égales. Les quatre buts ponctuels sont distincts.
**Hypothèse à tester**, sans la déclarer cause prouvée : caractériser la gêne
terminale entre buts proches, puis faire évoluer le contrat natif commun et
sa composition si les observations le justifient. Garder les prévisions,
la physique, l’ordre des préfixes, les budgets et les réglages utilisateur.
Ne pas imposer implicitement une région 3D pré-projection aux routes ordinaires.
Les autres capacités et l’orchestration des hôtes restent sous ARCH-001.

## Validation du lot intégré

Figures reproduites depuis les rapports natifs avec
[`render_arrival_projection.py`](../../../../tools/visualization/render_arrival_projection.py)
et [`render_crowd_arrival_region.py`](../../../../tools/visualization/render_crowd_arrival_region.py)
avec `--side-by-side --after-label "Essai intérieur rejeté"`. Le premier outil
refuse d’inférer un rayon dérivé absent des anciens rapports de formation,
placement ou réservations. Les images ont été inspectées ; la dernière garde
de lecture conserve l’image de projection octet pour octet.

Studio et le desktop sont reconstruits sur la production rétablie. Les **22/22
contrats Windows** passent : les 19 qui rejetaient l’essai, puis les gardes
de producteur, d’oracle et les 12 scènes d’arrivée historiques. Le mode exact ponctuel
reste un diagnostic manuel négatif, pas un test positif retiré pour faire passer
la suite. Les 158 tests d’outillage et les contrôles de génération, baseline numérique
164, racines IDE et documentation publique passent ; détails dans les archives. Les traces de l’essai ne sont pas celles
du produit intégré. Les SDK/benchmarks/FFM antérieurs sont hérités par identité
du code, sans annonce de nouvelle campagne globale. Les refus CBS exacts
restent hors du périmètre de livraison borné accepté et ne sont pas rouverts.
