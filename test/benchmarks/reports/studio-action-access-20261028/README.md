# Studio : permission de projeter les accès et défauts de capacités

KIN-001 / ARCH-001 / REG-002, base `8f0f95f2`, 28 octobre 2026.

La limite héritée `max(cellSize*2, cellHeight*2)` était un choix d'admission
des accès authored, sans garantie structurelle justifiant deux cellules.
`ActorActionSettings.accessProjectionCells` porte maintenant ce choix : défaut
2 issu du schéma, zéro pour un point exact, nombre fini non négatif choisi par
l'utilisateur. Le rayon est ce choix multiplié par la plus grande dimension de
cellule. La métadonnée native `endpointProjectionTolerance` exprime une incertitude
de résolution ; elle n'est pas une permission de déplacer un accès.

Le calcul pur `permitsAccessProjection` vérifie les valeurs puis la distance
euclidienne. Les différences et la norme en double évitent le sous/dépassement
du carré en float ; les produits de deux floats finis restent représentables.
Temps/espace auxiliaire O(1) pour trois coordonnées, aucune allocation ni callback.
Ce coût concerne le calcul, pas la requête au provider, les sweeps ou le planning.
Aucun gain CPU/RSS global n'est revendiqué.

Intent reste dans l'acteur ; le provider natif propose le point, le calcul
applique seulement sa permission. Les guides/courbes restent candidats privés,
contrôlés avec BodyAudit ; Runner conserve l'admission et le service natif son
cycle de vie et l'autorité. Le helper de requête emprunte `INavigationProvider`,
sans deuxième moteur, registre ou chemin de publication. Les refus de projection
d'un lien optionnel ne refusent pas une marche qui n'a pas besoin de ce lien.
Le panneau emprunte la configuration et invalide la scène via `Application::changed`.

Les neuf défauts numériques de capacités gardent leurs valeurs. Pente et marche
réutilisent les défauts Ground existants ; les sept autres valeurs viennent du
groupe `runtime.studioCapabilities`, sans copier ni relever les défauts Ground.
Le baseline numérique natif reste à 164 candidats. Les choix déjà sauvegardés
restent prioritaires sur ces défauts.

Le schéma de scène passe à 12 : un lecteur 11 ne doit pas ignorer la permission.
Lecture 10 et 11 conservée ; omission du seul nouveau champ dans 11 hérite de
2 tout en conservant les six choix précédents. Le lecteur 11 construit à la
base accepte l'entrée 11 et refuse 12. Son exit 1 à zéro pas prouve l'acceptation
du format, pas une arrivée. Clé dans le catalogue `actor_actions`, constante C++,
C et Java générées ; aucun algorithme copié dans les bindings.

## Cinq catégories ciblées

- Défauts/persistance : neuf capacités, sept choix d'action, roundtrip, deux
  versions anciennes et entrée 12 ; ancien lecteur refusé sans perte silencieuse.
- Bornes : 108 combinaisons d'échelle, rapport de cellules, permission, axe et
  sens ; frontière incluse et floats immédiatement intérieur/extérieur. Dix-sept
  entrées invalides refusées, trois échelles numériques avec translation/symétrie,
  et produit/soustraction aux bornes float. Ce sont des calculs de points, pas
  des maillages extrêmes déclarés constructibles.
- Accès complets : échelle/escalade, deux sens, quatre permissions : huit refus
  attendus et huit arrivées, une action exécutée/acquittée par arrivée.
- Séparation des garanties : trois obstacles au-dessus de l'échelle restent
  refusés par le corps avec une permission élargie ; deux marches ordinaires
  arrivent sans action avec une permission de projection nulle.
- Consommateurs : codec et contrat d'action partagent la même suite de calcul ;
  la saisie réelle ImGui du nouveau champ est vérifiée avec les deux anciennes.
  Continuations, réservations d'actions et modèles restent rejoués directement.

La première campagne Windows conserve un échec de fixture : `completeActions`
renvoie des pas, comparés par erreur à un nombre d'actions. Ses huit autres
contrats passent. L'attendu est corrigé ; le helper conserve son assertion d'une
unique action acquittée. Seul ce contrat est relancé ensuite, puis enrichi des
deux marches et relancé seul par OS. Linux conserve aussi huit contrats passants.
Ne pas annoncer la première campagne Windows entièrement verte : les reçus
distinguent les huit consommateurs et le contrat corrigé. Aucun scope auto/full,
benchmark, main FFM ou autre campagne native n'est lancé.

Huit unités strictes passent ; calcul et contrat d'actions final passent aussi
le contrôle cognitif à 25. Les anciennes dettes step30/schedule68/panneau42 ne
sont pas requalifiées. `compileJava` seul passe pour les constantes générées.
Memcheck du codec et du calcul partagé : 10 673 allocations/libérations,
zéro erreur et zéro octet restant. Le sweep Jolt incompatible avec LibVEX 3.22
n'est pas relancé ; cela ne qualifie pas sa mémoire ou les contacts physiques.

Quatre parcours historiques par OS arrivent ; leurs 1 709 points de guides par
défaut restent identiques à la référence retenue avant le lot. Les quatre
bibliothèques natives C++/C Windows/Linux sont identiques à la base. Les rapports
restent `physics=not_simulated`, `verdict=unverified` ; contacts, mutations après
publication, autres corps/modèles et jerk continu restent ouverts sous KIN-001.

![Contrats mesurés dans ce lot](metrics.png)

Les nombres sont des cas/champs vérifiés, pas un nombre de mondes tous qualifiés.
Les 108 variantes de calcul sont partagées par deux consommateurs ; elles ne
sont pas comptées comme 216 variantes distinctes. `n/a` signifie GUI absente du
build Linux. L'archive conserve entrées, sources et reçus, y compris l'erreur de
fixture ; les copies générées sont retirées après comparaison intégrale.
Les 257 fichiers bruts (78 095 586 octets) tiennent dans une archive de
1 536 876 octets. Le [retrait vérifié](cleanup.json) libère92 186 561 octets
logiques de copies ; builds configurés et référence historique ouverte conservés.

Rejeu du composant : scopes `studio-action-settings` et, seulement dans le build
graphique Windows, `studio-action-controls`, avec les chemins des fichiers
modifiés. Pour une modification du seul test d'action, le reçu conserve le scope
ponctuel `studio-access-contract` et son unique cible/CTest. Vérification des
preuves : `python test/benchmarks/reports/studio-action-access-20261028/verify.py --check-source`.

127/222 cases cochées, 95 ouvertes, 11 tickets actifs ; aucun ticket composite clos.
Projection des accès et neuf défauts de capacités numériques sont migrés ; les
autres préréglages/fallbacks Studio et contextes interopérations restent ouverts.
