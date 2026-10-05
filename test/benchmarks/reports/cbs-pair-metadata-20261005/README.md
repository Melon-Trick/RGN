# CBS : mots de métadonnées empruntés au stockage admis

PLAN-001 / ARCH-001 / REG-002, **5 octobre 2026**, référence `54e2c05e`.
Chaque entrée du cache possède maintenant un membre uint32 indépendant des
certificats. Il tient dans l'étendue existante : **64/56 octets**, même capacité
maximale de **2 048 slots**, aucune allocation supplémentaire. Le propriétaire
query-local expose des vues typées synchrones, readonly depuis un owner const.
Les écritures de certificats préservent les mots, même après collision/éviction.
Aucun algorithme de groupe ou hint refusé n'est activé.

## Cinq catégories

1. **Kernel et substitution** : deux dispositions de membres, six valeurs uint32,
   tags à bit haut et payloads NaN voisins intacts ; préfixes0/moitié/plein/hors
   capacité/SIZE_MAX et stockage vide. Concepts readable/writable distincts,
   façade const autorisée sur cellules mutables, cellules const non modifiables.
   Le helper projette un membre typé sans casts ni accès au padding ; kernel
   **1/1 lié sans navigation**. Aucune logique CBS dans framework/memory.
2. **Certificats, ressources et refus** : deux backends × quatre capacités
   1/7/16/2 048 ×256 séquences = **2 048 cas** avec mots non nuls ; valeurs,
   exactitude, signed zero/noPath scalaires et minima contrôlés par l'assertion
   historique partagée. Mots zéro après la première admission, vues avant
   admission vides, snapshot readonly vivant, copies stables et pic PMR exact.
   Chaque scénario garde513 lectures payées et zéro mémoire vivante au retour.
   **18 préfixes** quota/cancel/OOM laissent une vue vide sans allocation ;
   **deux publications invalides** gardent métadonnées et certificat antérieur.
3. **Historique et plateformes** : traces avant/après exactes des slots
   **6 883 840 opérations /890 589 976 octets** et du priming
   **69 336 opérations /8 107 200 octets**. Les streams sont hashés sans dump
   massif. Fixtures Clang22/Linux et GCC13/Windows x86_64 O2 stricts passent.
   CBS **11/11**, élargi/Recast édité/deux sens **18/18**, coordination **35/35**,
   Gradle nativeTest/Javadoc/publication locale sur le même build réutilisé.
4. **Studio et timings** : quatre originaux puis six variantes ordre/transform/
   profils mixtes, tous les champs non temporels exacts, **scratch compris**.
   Les deux12 arrivent ; huit24 restent refusés au million. Le prérejeu privé
   utilisait initialement une référence précompactage : ses sorties conservées
   ont été réévaluées contre la référence actuelle, sans rerun ni seuil relâché.
   Le rejeu intégré compare directement la référence actuelle. Vingt benchmarks
   reliés au même driver :19 identiques, navigation-engine seul modifié ; contrat
   absolu et comparaison contrôlée passent. Huit catalogues2/16/64/128 dans
   les deux sens passent leurs ressources et timings contrôlés. Le hash protège
   maintenant tout stdout, octets compris. Aucun gain CPU annoncé, streaming
   refusé/inconclusif conservé par identité ; autres machines non qualifiées.
5. **Architecture et conventions** : contrat technique de cellules et contrat
   métier du propriétaire distincts ; projection de membre réutilisée par les
   deux caches, publication commune, aucune branche d'algorithme dans les
   consommateurs. Cinq unités Clang-tidy strictes passent ; nouvelles fonctions
   ≤8, projection/read/write/prefix1, allocation6, lecture payée4, preview11.
   Un premier driver de lint privé manquait son include de fixtures historiques :
   refus archivé, driver réparé sans modifier les sources pour masquer le défaut.
   constrainedPairBounds22 préexistant reste suivi ; aucune conformité globale.
   Imports Java, identité RGN, IDE et diff passent. Aucun dossier/package vidé.
   Le renderer des ressources est partagé ; son ancien PNG est identique par SHA.

## Contrat et limites

Les vues n'allouent pas, ne chargent pas de travail et ne retiennent aucun
callback. Une lecture/écriture exige un indice dans size(); un préfixe hors
capacité est absent avant toute opération de span. Le propriétaire n'est ni
copiable ni déplaçable et garde les objets admis jusqu'à sa destruction ; les
vues expirent avec lui. Le client possède initialisation, reset, sémantique et
synchronisation. Les mots ne prouvent aucune identité de requête, admissibilité
ou exactitude ; les coûts restent soumis aux oracles et à leurs lectures payées.
Ce service privé n'ajoute aucun mode C++ public/C/Java et ne qualifie pas la
mémoire totale, toute situation physique, ARM64/macOS ou GPU.

Prochaine action : injecter un historique de paires à capacité explicitement
admise dans ces mots, sous contrat propre et sans les4 096 octets hors PMR des
essais rejetés ; revalider l'identité complète puis les coûts par le cache payé.
Qualifier la preuve entière avant tout renforcement, puis quatre originaux
avant variantes, sans compenser une hausse de mémoire/travail par un ancien gain.
Les groupes rejetés restent hors moteur, ainsi que leurs conversions numériques
expérimentales. Aucun ticket clos : huit24 et autres limites PLAN-001 ouverts.

Logs, scènes, sources, producteurs et receipts dans evidence.zip ; CRC et SHA
par entrée vérifiés. Reproduire avec les scopes de tools/test/DEVELOPMENT.md,
le driver de contrats et tools/test/NATIVE_REGRESSION.md. Bibliothèque de
référence conservée sous Linux avec son SHA, exclue du ZIP avec les exécutables.

![Ressources natives mesurées](resources.png)
Gris : référence ; vert : métadonnées ; bleu : travail inchangé. Axes communs,
configuration réelle ; les refus restent affichés comme refus dans les receipts.
