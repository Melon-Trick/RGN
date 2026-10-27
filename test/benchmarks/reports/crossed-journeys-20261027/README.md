# Curseur ordonné : parcours croisés et retours proches

KIN-001 / ARCH-001 / REG-002, 27 octobre 2026, base `bf6e7c24`.
Le contrôle du curseur est qualifié dans son contrat natif de chemin admis :
frontières d'action explicites, préfixe continu ordonné, croisements et retours
proches avec observations admissibles. La case correspondante de `remaining`
est close ; les autres qualifications de physique, lifecycle et routes
multi-providers restent distinctes et ouvertes. Aucun ticket global n'est clos.

## Défaut et correction partagée

La matrice de parcours complets révèle un défaut que les seules observations
échantillonnées ne voyaient pas : sur une spline naturelle croisée, échelle 4 et
portée utilisateur 32 m, les commandes restent valides mais le curseur stagne.
La cible d'une branche future reste orientée vers l'avant tout en ramenant le
corps vers l'intérieur du préfixe encore non parcouru. Le test permanent échoue
sur Windows et Linux, sans changement de budget. La reproduction garde zéro
arrivée après 4 096 pas, contre arrivée au repos **au pas 951 après correction**.

La prévisualisation et la projection utilisent maintenant le même calendrier
de cordes de courbe et la même branche strictement avant. À une frontière de
branche, la cible demandée est projetée avec le kernel existant : une continuation
dont la projection reste dans le voisinage terminal de cette branche conserve
sa portée ; une cible revenant dans son intérieur est bornée à son extrémité.
Le voisinage utilise la tolérance waypoint publique. Aucun nouveau réglage,
epsilon métier, défaut, budget, mode ou ABI. La tolérance finale reste séparée.
La direction différentielle devenue inutile dans le point de lecture privé est
retirée ; l'ancienne prévisualisation concurrente est remplacée.

Les données de tentative restent locales et empruntées. Deux lectures bornées
au plus dans cette prévisualisation : O((Q+S) log A), Q intervalles de grille,
S spans visités et A échantillons d'arc ; O(1) mémoire auxiliaire, aucune nouvelle
allocation ou rétention. Les callbacks monde, fitting et réclamation restent
exclus de ce calcul pur. Réutiliser le kernel évite de maintenir une seconde
projection de proximité. Aucun gain CPU général ou optimisation asymptotique
n'est revendiqué.

Intent reste dans les réglages de l'appelant ; le candidat de guidance ne publie
rien ; les certificats de support/cinématique et l'admission ne changent pas.
Le contrôleur/Engine conserve l'unique autorité et l'hôte acquitte les actions.
Aucune scène, coordonnée, identité ou exception de fixture dans la production.

## Cinq catégories ciblées

| Catégorie | Preuve conservée |
| --- | --- |
| Reproduction / causalité | Rouge Windows/Linux sur la même nouvelle fixture permanente ; reproduction isolée avant/après, sans relever les 4 096 pas. Borne systématique rejetée : 256 parcours passent mais ancien replan Ground refuse son budget. Autoriser simplement le successeur proche ne corrige pas ce refus. Le critère de projection conserve le S Ground et corrige le croisement. |
| Variations / progression | **256 parcours permanents par OS**, quatre modes (linéaire, Hermite, Catmull–Rom, spline naturelle), croisement/retour proche, deux sens, deux échelles, deux portées, nominal/correction hôte, XY/orientation verticale translatée. Tous utilisent l'horizon de prévision par défaut. Les modes ajustés doivent réellement fournir une courbe, sans fallback discret silencieux. Rayon positif, commandes intégrées, vitesse/accélération/décélération/jerk et support balayé contrôlés par pas ; passage par la portion intermédiaire, destination réelle et repos exigés. Les 512 anciens départs et 100 boucles complètes restent passants. |
| Consommateurs / frontières | **Quatre tests directs par OS**, sélection explicite via `development.py` : movement-controller, ground-motion-corpus (Dungeon édité et deux sens), provider-link-motion et engine-action-execution. Ces deux derniers vérifient les portions de deux liens locaux, les identités C/C++, le refus d'un chemin brut non découpé, une boucle avant l'action et son déblocage seulement après le préfixe, ainsi que le playback réel/acquitté entre deux régions Volume, dans les deux sens et avec routages retenus. Refus/timeout/annulation conservent leurs contrats. |
| Revue / mémoire | Deux unités Clang strictes passent : contrôleur consommateur du header et tests. Memcheck de la seule reproduction corrigée : **40 allocations/libérations, zéro erreur/fuite**, même arrivée au pas 951. Revue du header public final : commentaire/formatage seulement après compilation, sans changement de déclaration. |
| Coût / preuve visuelle | Seul benchmark navigation-engine concerné, mêmes workload et baseline, huit triplets et contrôles : **31,563→31,716 ms sous 36,563 ms**, contrôle 31,780 ms stable. Métriques fonctionnelles/ressources et gardes absolus passent. Référence : ELF entier qualifié du lot précédent, workload objet identique au bit près, pas de copie du SDK. Traces natives rendues avec l'outil existant puis inspectées. |

Le contrôle du curseur s'appuie aussi sur les [192 admissions de frontières et
croisements historiques](../ordered-cursor-admission-20261027/README.md), dont les
refus restent conservés. Cette qualification termine cette obligation locale ;
elle ne remplace pas les campagnes physiques/multi-actions/annulations pendant
action suivies dans leurs propres cases. La préparation d'un plan à plusieurs
portions n'est pas présentée comme son exécution physique complète.

![Observations natives avant/après](crossed-journey.png)

Orange : observations avant, limite atteinte sans arrivée. Bleu : observations
après, arrivée au repos. Noir : repères de la trace avant, pas une arrivée.
Même repère et même échelle ; les longueurs affichées concernent les segments
échantillonnés dessinés, pas l'intégrale de la trajectoire ou le déplacement
physique total. La donnée native brute reste dans l'archive.

## Limites, recherche et rétention

La correction d'observation est une action explicite de l'hôte dans la fixture ;
le déplacement de correction lui-même n'est pas certifié par le contrôleur.
Les pas natifs suivants le sont. Le support retenu de cette matrice est un
demi-espace, pas un contacteur de corps non sphérique ou une simulation hôte.
Une campagne finie ne prouve pas toute progression : chemins réguliers admis et
observations compatibles sont les hypothèses. Localisation après téléportation,
cusps, changements de monde, jerk physique continu et cas multi-providers de
lifecycle restent ouverts. Aucun passage Java/FFM/Studio, CBS, GPU ou global
n'est annoncé ; les autres benchmarks n'ont pas été relancés. Le profil daté du
[lot précédent](../ordered-trajectory-window-20261027/README.md) reste disponible,
sans être renommé en profil frais de cette correction.

La [documentation primaire Nav2](https://github.com/ros-navigation/navigation2/blob/main/nav2_regulated_pure_pursuit_controller/README.md)
a été consultée pour le cadrage : la portée de poursuite dépend du véhicule,
de sa réponse et de sa vitesse. Ce constat ne justifie ici ni un nouveau défaut,
ni une réduction arbitraire de la portée choisie ; l'admission topologique est
traitée dans le kernel partagé RGN, sans dépendance ou portage de Nav2.

Les premiers essais de diagnostic ont rencontré un include de fixture et un
chemin d'objet Windows incorrects ; ils n'ont pas changé les sources de
production. Le lanceur rejette aussi le premier scope incomplet avant compilation.
Les échecs fonctionnels pertinents, sources et objets des propositions rejetées
restent dans l'archive. Les SDK configurés sont réutilisés. Les rapports WSL sont
copiés depuis `/tmp` puis leur scratch est retiré. Après vérification intégrale de
`evidence.zip`, `cleanup.json` recense uniquement les fichiers du lot retirés.
Le retrait porte sur 15 214 082 octets logiques, conservés dans une archive de
3 394 372 octets ; SDK courants et référence précédente inchangés, aucune mesure
de taille allouée NTFS/VHD ou RSS déduite.

```text
python test/benchmarks/reports/crossed-journeys-20261027/verify.py --check-source
```
