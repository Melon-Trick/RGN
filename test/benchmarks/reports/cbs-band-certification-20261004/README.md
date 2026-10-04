# CBS : certification des bandes sous contrat

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `f53d79f5`.
La certification relative avait son scan/cache/algorithme dans le helper des
contraintes. Elle dépend maintenant d’un contrat explicite : implémentation
exacte `relative_bands/exact_contiguous.h`, choix central `cbs/band_certification.h`.
`ReservationDelayBands` conserve cache/PMR et publication après résultat complet.
Géométrie continue, admission avant clone, fermeture et propagation partagées.

## Cinq catégories

1. **Oracle physique et substitution** : ancien parcours capturé, natif et
   politique de forwarding, chacun **216 configurations / 20 952 demandes de
   bande / 41 904 vérifications de référence**. Trois échelles0,001/1/10000,
   trois permutations d’axes et translation, deux origines temporelles0/64,
   quantums dyadiques0,25/0,5, deux orientations, trois ordres de requête.
   Grille relative[-48,48], horizons128 après origine, rayon cumulé0,25×échelle.
   Toutes les composantes comparées au vrai oracle continu entier, avec shift
   commun7. Résultats/cache et hash de trace payée identiques
   `15076468333398571159`. Ce sont des demandes de bande, pas ce nombre de misses.
2. **Discontinuité, identités, contrôle et ownership** : vrai exemple de bandes
   **[-2,2] / [14,18]**, départ8 sûr. Une politique d’enveloppe qui comble les
   trous est rejetée par la même fixture ; elle reste uniquement dans les preuves.
   **198 préfixes** budget/annulation pour chaque parcours, arrêt avant charge
   excédentaire, pas de certificat/cache partiel ; retry complet et ancien
   certificat toujours lisible. Cinq gardes d’identité, routes1/SIZE_MAX et
   orientation échangée ; cache/index PMR entièrement libérés.
3. **Anciens consommateurs et parité** : cinq API natives recompilées, main
   **CBS11/11, Recast18/18** (mondes édités/deux sens), **coordination35/35**,
   Gradle nativeTest/Javadoc/publication locale. Nouveaux contrats natifs retenus
   avec les anciennes régressions (contraintes/no-clone/double comptage).
4. **Studio et non-régression** : dix replays12/24, deux sens, corps/ordre/repère ;
   routes/coûts/statuts/arrivées/clearance/contrôles/états/pics scratch exacts.
   Huit catalogues natifs,8 rounds contrôlés : **452,683 →460,617 ms**,
   contrôle463,588 ms, garde10%/5ms inchangé, PASS ; aucun gain revendiqué.
   Vingt benchmarks hashés : seul navigation-engine change, nouveau contrat
   absolu et comparatif contrôlé passent ;19 autres héritent par identité exacte.
   **20/21**, streaming inchangé en échec/inconclusif, aucun retry ni seuil modifié.
5. **Architecture et conventions** : algorithme sous contrat/implémentation/
   composition distincts, décisions valeurs sans références retenues, callbacks
   synchrones empruntés et géométrie partagée. Certification orchestrée9→2,
   scan cohésif9 ; fixtures physiques9, contrôle unitaire6, campagne4 et axes3.
   Seuil0 de complexité est un inventaire, pas un garde. Lint strict main3/3 et
   trial2/2 ; includes/entiers/condition à effet réparés sans suppression ni
   changement du résultat/de la trace. Imports Java/RGN/IDE/diff passent.
   Pas de nouveau mode/ABI/Java ; aucun source retiré/dossier devenu vide.

![Composantes issues des sorties natives](components.png)

À gauche, projection x/y des positions réellement exportées ; z constant11m,
deux passages de B au croisement aux temps3–5 et11–13. À droite, points rouges
en conflit, verts sûrs, grisé pour chaque composante entière. Le certificat ne
comble pas les départs sûrs ; le dessin n’établit pas une bande continue hors grille.
JSON natif et exporteur conservés ; rayon/quantum/horizon décrivent le vrai run.

## Capacités et limites

Entrées : domaine relatif déjà certifié, indices/routes admis, cap≤INT64_MAX/4
et départ dans[-cap,cap]. Cache emprunté d’un même catalogue/clock, rempli
uniquement par des certificats complets. Le résultat certifie la composante
contiguë maximale contenant le départ, ou aucun conflit à ce départ ; plusieurs
paires de segments peuvent produire plusieurs composantes. Chaque lookup est
payé, chaque requête physique passe par l’oracle chargé, contrôle propagé sans
publication partielle. La décision cached évite seulement une nouvelle insertion.
L’implémentation ne retient ni cache ni callback, n’alloue et ne publie rien.
L’orchestrateur garde durée de vie, PMR et insertion atomique du résultat.

Les dix Studio gardent notamment les24 originaux371/198 états et
5 463 944/5 301 776 octets. Les huit24 restent au million et zéro arrivée,
hôte `not_simulated`. Campagne finie, pas de garantie de progrès universel,
de convexité globale, de nouveau modèle corporel ou de portabilité.
PLAN-001/ARCH-001/REG-002 restent ouverts. Prochaine action : comparer un
certificat conservateur par paires de segments sans combler les départs sûrs,
avec fallback complet, preuve numérique et budgets conservés.

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25 ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL HEAD c738208ce6e18a2b83eb3d1b52e892d73479ad5f vérifié ; Windows propre
avant isolation, référence f53d79f5 gelée. .a/runner finaux bit-identiques aux
dix replays ; lourds .a/.o/ELF sous Linux/tmp. Le producteur du comparatif a
repris la mesure après un conflit de nom de variable à la suite du link ; aucune
mesure, seuil ou campagne Studio répétée pour cet incident d’orchestration.
Rejouer les producteurs sur f53d79f5 en adaptant les chemins et réutilisant le
build configuré ; geler le header avant de capturer son ancien parcours.
Sources finales/ancien kernel/contre-exemple, scènes/JSON, XML/Java, diagnostics
de lint et corrections, timing, export et producteurs dans
[evidence.zip](evidence.zip) : **300 entrées**, **1454825
octets**, SHA-256 `4f0749359512abcee7aa504dbe9ee9729c4da3abf3c389d2e7eda719c38700d0`. Archive relue ;
[manifest](manifest.json), [résultats](summary.json), [gardes](guards.json).
Preuves bornées ; aucun nouveau scan ou rejeu global affirmé.
