# Transaction atomique de prévisions par sous-groupe

Qualification du 19 octobre 2026, référence `62b54e4e`. Le service interne de
remplacement traite maintenant un sous-groupe ordonné de K prévisions, avec le
même noyau de certification et les mêmes ledgers. L'appel historique par paire
devient un adaptateur à deux entrées sur pile. Aucun algorithme de sélection de
groupe supplémentaire n'est activé dans le produit : ce lot prépare la coopération
de plusieurs agents et ne résout pas encore les neuf refus locaux.

## Contrat et architecture

Le contrat emprunté `IntentForecastReplacement` et son service restent dans
`motion/avoidance/intents/intent_forecast_replacement`. Les essais proviennent du
rollout physique partagé. Identités, observations, configuration et ressources
doivent correspondre aux slots ; les essais ne peuvent aliaser les participants.
Le service vérifie les paires d'essais et chaque essai contre les participants
inchangés, puis réserve toutes les fins avant toute mutation du groupe. Les
échanges finaux n'allouent pas et n'appellent aucun callback. Refus, annulation
ou exception laissent le groupe et ses commandes intacts ; capacités temporaires
et travail déjà consommé peuvent évoluer. Les anciens payloads reviennent aux
essais du propriétaire appelant pour leur destruction.

Les politiques appelantes conservent l'autorisation de choisir les acteurs. Ce
service n'autorise pas à déplacer un corps garé, ne publie pas de mouvement hôte
et ne garantit ni progression ni arrivée. Il n'ajoute aucun mode public, ABI,
schéma, réglage, défaut ou plafond. Aucun ancien moteur de transaction n'est
conservé en parallèle ; l'adaptateur utilisé délègue au service commun.

Pour N participants, K essais et P points d'essais : bookkeeping O(K²+NK),
mémoire auxiliaire/retenue de bookkeeping O(1). La certification effectue
K(K−1)/2+K(N−K) appels à l'oracle, dont longueurs de trajectoires, callbacks
géométriques et charges de travail restent des coûts distincts. La réservation
peut copier O(P) points avec recouvrement temporaire ancien/nouveau facturé au
même ledger. Les fins des autres participants s'étendent sans allocation ; les
échanges de payloads et commandes prennent O(K), hors destruction ultérieure
des anciens payloads/contrôleurs. C'est une généralisation, sans gain asymptotique
ni gain CPU revendiqué. Ces limites sont commentées dans l'implémentation.

## Cinq catégories de validation

1. **Sous-groupes et refus.** 72 variantes positives couvrent N=4/7,
   K=1/3/N, trois axes, deux échelles et deux ordres. Les trois frontières de
   croissance des holds sont vérifiées avec exception et annulation. Douze
   requêtes malformées, collisions continues entre essais ou avec un tiers,
   quotas locaux/partagés et travail cumulé conservent les garanties atomiques.
   Six contrats ciblés par plateforme, puis le contrat final maintenu, passent.
2. **Compatibilité par paire.** Le même client des anciens contrats est lié
   séparément à l'archive native figée et à la candidate. Les 84 appels produisent
   une trace canonique de 117 974 octets identique bit à bit : résultats, témoins,
   compteurs, crédits, commandes, points, états et bounds, y compris les refus
   et exceptions. SHA-256 :
   `375f2dde2d08b9fee4d735d06f4d3fe568d162dad41d67fb438b0f2c3073ebac`.
3. **Architecture et consommateurs.** Quatre contrôles stricts Clang/tidy passent.
   La TU de tests n'a plus de dépassement du seuil cognitif 25 après extraction
   des opérations par cas ; dépassements initial 36 et hérité 29 conservés dans
   les preuves. ASan/UBSan ciblent la transaction modifiée et son client ; les
   autres objets liés ne sont pas instrumentés. Sur Windows et Linux, 41 contrats
   consommateurs, Java `nativeTest`, build et publication locale passent, avec
   frontières C/Java, corpus Recast édité/inversé et consommateurs Studio.
   Le desktop Windows compile et son contrat de frontières passe ; aucune
   session GUI interactive ni qualification globale Studio n'est revendiquée.
4. **Replays historiques.** Par plateforme : 108 rapports/768 arrivées,
   27 rapports Ground/96 arrivées, huit catalogues CBS bornés/192 arrivées,
   six grands replays prolongés/124 événements d'arrivée. Tous les faits hors
   durées sont conservés, sans normaliser les ressources ; audits corporels
   supportés passants. Les six grands rapports restent `failed`. Leurs états
   terminaux sont inchangés : 46/64/56/64/46/46, soit 322 observations ; le
   mélange conserve 18 actifs bloqués. Ce sont des préservations, pas six succès.
5. **Benchmarks et profil.** Sur 21 entrées protégées, 20 exécutables liés
   sont identiques par SHA-256 et conservent les
   [preuves datées](../ground-route-observation-20261019/README.md).
   Seul avoidance change : contrats absolus référence/candidat et comparaison
   contrôlée passent sous les gardes existants, sans assouplissement. Médianes
   71,969 ms référence et 75,389 ms candidat, limite 79,166 ms ; contrôle référence
   73,984 ms. Aucun gain CPU revendiqué. Le profil candidat 49 Hz/DWARF 49152,
   1024 pages, sur mélange64/3600 pas n'a ni perte ni symbole inconnu et conserve
   tous les faits hors CPU. Temps CPU échantillonné 39,143 s ; arrêt 65,90 %, rollout
   24,82 %, certification par paire 14,55 %, amélioration par paire 22,94 % inclusifs
   (zones imbriquées, pourcentages non additionnables). Le PNG a été inspecté.

## Preuves et limites

[Qualification](qualification.json), [manifeste](manifest.json) et
[archive complète](evidence.tar.xz) retiennent commandes, logs, données, snapshots
et recettes. Chaque membre de l'archive est relu et vérifié par SHA-256.
L'ancien défaut d'include direct et les dépassements cognitifs avant réparation
restent visibles. Le premier traceur privé déréférençait un ledger optionnel nul :
c'est un échec du montage A/B, corrigé avant comparaison, conservé dans
`pair-compatibility-setup` ; l'ancien exécutable natif passe indépendamment.

Suite : évaluer une coordination bornée des composantes actives au-dessus du
service commun, avec autorisation explicite des acteurs, budgets cumulés,
certification complète et préservation des réussites individuelles. Aucun refus
historique ni point de `remaining` n'est clos par ce seul socle.

![Profil CPU — largeur proportionnelle au temps échantillonné ; piles imbriquées](flamegraph.png)

[Flamegraph interactif](flamegraph.svg).
