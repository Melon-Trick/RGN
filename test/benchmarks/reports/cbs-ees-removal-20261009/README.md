# Retrait EES — PLAN-001 / ARCH-001

Demande utilisateur du 9 octobre : retirer EES après son résultat historique
7/10 contre borné10/10 aux mêmes caps. Référence : `269d7c3c`.

Le catalogue ABI1.124 conserve exact0 et borné1. L’identité2 est retirée et
ne doit jamais être réutilisée ; C++/C/Java et les documents Studio la refusent
sans conversion. Les structures et préfixes historiques gardent leur layout.
Java exige le runtime1.124. Le retrait des constantes C++/C/Java est intentionnel.

Le modèle appris, la file EES et ses contrats exclusifs d’observation/lifecycle
sont supprimés, ainsi que leurs enregistrements et tests dédiés. Le moteur
partagé dépend encore des contrats de domaine, sélection, Open/factory et
rétention. Aucun algorithme de domaine ou kernel physique n’est supprimé.
La sélection bornée inspecte toujours toutes les paires dans le même ordre et
paie les mêmes consultations ; seul le comptage destiné à EES disparaît.

Les douze cartes Ground/Volume sont conservées en borné1,25 ; les trois grands
retours bornés gardent leurs oracles d’arrivée. Les anciens rapports EES restent
des preuves historiques, reproductibles sur leur commit, sans code de recherche
actif. Le renderer `render_cbs_composition.py --guidance ees` reste un outil
optionnel de lecture des anciens CSV ; il ne permet pas d’exécuter EES.
Les références de validation sous `build/` sont conservées. Les deux fichiers
supprimés laissent leurs répertoires propriétaires non vides.

Quatre catégories qualifiées sous Windows/GCC13 Release, caps et délais
historiques conservés :

1. **Contrats et architecture du retrait** : le contrôle de l’identité2 échoue
   sur le catalogue de `269d7c3c`, puis passe sur le catalogue actuel. Les préfixes
   C40/48 restent exacts. Les consommateurs C/Java et le document Studio refusent
   l’identité retirée ; le CLI de corpus refuse son ancien flag sans créer de CSV.
   Le garde de packages passe : sept injections conservées, la dépendance interdite
   vers EES remplacée par la même dépendance vers la stratégie bornée restante.
   Discovery CMake/CI/scripts/imports/docs/tests : six CTest exclusivement EES
   retirés, deux groupes de cartes conservés et renommés ; propriétés des391
   autres tests identiques,125 commandes disponibles identiques. Les266 autres
   commandes sont non résolues dans au moins un catalogue, pas qualifiées ici.
   [Inventaire](catalog-retirement.json), [garde final](retirement-guard/tests.log).
2. **Contrats natifs et transport** : CBS/Recast22/22, complément7/7 (trois
   facteurs, occupation, Engine et deux consommateurs Studio historiques),
   coordination38/38 native et bindings7/7. Les replays Recast conservent mondes
   édités, directions et catalogues2/4/8/16. Java FFM, contrats, imports,
   architecture, Spotless, Javadoc et publication locale passent ; Gradle
   réutilise la compilation. [CBS](cbs-scale/regression.json),
   [complément](cbs-complement/regression.json),
   [coordination native](coordination/tests.log),
   [bindings/Java](bindings/regression.json).
3. **Conservation stricte** :3456 paires minimal/relatif face à l’oracle physique
   exhaustif, facteurs1/1,25/2, ordre, repère, corps et horloge ;51840 champs
   identiques, y compris chaque travail/admission/pic. CSV identique octet par
   octet à la référence du correctif de bandes de contact ; son SHA est vérifié
   contre le rapport retenu. Les24 refus de ressources et leases restent testés.
   Les six tests de l’outillage de sélection passent.
   [Comparaison](corpus-receipt.json), [contrôle reproductible](compare_remaining.py).
4. **Studio et grands catalogues** : desktop et runner compilés ; douze cartes
   Ground/Volume, entrepôt/corniche/anneaux/puits, aller/retour :36 arrivées.
   Deux groupes CTest passent aux timeouts240 inchangés, Volume213,48s ; aucun
   comparatif CPU n’en est déduit. Dix grands catalogues bornés1,25 arrivent
   (huit24 et deux12), caps1M contrôles/4096 admissions/64MiB. Leurs100 champs
   de catalogue sont exactement identiques à la référence, corps balayés sûrs.
   [Cartes](maps-measurements.json), [grands cas](large-measurements.json),
   [receipt](large-receipt.json).

Le visuel ci-dessous provient des quatre grands retours natifs, avec échelle
commune ; bleu signifie une arrivée vérifiée. Avant/après sont le CBS borné du
correctif de bandes de contact et celui après retrait EES, tous deux facteur1,25.
Image inspectée ; aucun temps CPU ou mémoire totale mesuré.

![Parcours borné conservé](bounded-conservation.png)

Les refus de validation initiaux ne sont pas comptés comme des passes : première
compilation rejetée sur un espace manquant dans `requires CbsOpenQueue`, réparé
avant qualification ; premier CBS21/22, garde en échec sur les permissions du
temporaire sandbox, puis22/22 avec TEMP/TMP dans le workspace. Coordination
native38/38 mais Java initialement rejeté par Spotless sur deux tableaux réduits
à une constante : format corrigé, bindings7/7 et toute la suite FFM/publication
passent ensuite. [Échec Java conservé](coordination/java.log). Aucun seuil, cap,
timeout ou oracle n’est abaissé. Les logs initiaux natifs restent sous
`build/cbs-ees-removal-20261009/{cbs,final-cbs}`.

Les [empreintes](source-fingerprints.json) identifient les sources, fichiers
retirés, archive, DLL, corpus, runner et desktop. Les scripts retenus utilisent
les mêmes arbres configurés via `tools/test/development.py` ; ne pas lancer leurs
builds simultanément. Les références historiques sont les rapports
`cbs-contact-band-guard-20261009` et leur commit. Le CSV complet n’est pas dupliqué :
identité vérifiée à son SHA, reconstruction depuis le rapport précédent.

Les huit grands exacts historiquement refusés restent ouverts. Ce lot ne
certifie pas un progrès universel, une amélioration CPU/mémoire totale, les
capacités hôtes non couvertes ou les autres plateformes. Aucun ticket clos.
