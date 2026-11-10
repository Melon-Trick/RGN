# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U04/U07 gardent
configurations communes/par profil et ressources bornées ; U20 garde les mouvements
et requêtes physiques chez l'hôte. Le produit complet et le backlog 17/22 restent
la cible : cinq obligations globales ouvertes, aucune réduction aux témoins.

Le [DSL natif de profils](docs/kernel.md#native-profile-following-chain), les
[requêtes possédées](docs/kernel.md#native-agent-request), le
[contexte capturé](docs/kernel.md#native-navigation-context) et la
[composition native des sources sous profil résolu](docs/kernel.md#native-source-composition)
sont les propriétaires à consommer. Leurs décisions et preuves se trouvent dans
[architecture](docs/architecture.md#native-source-composition) et
[build](docs/build.md#native-source-composition). Ils ne prouvent pas encore la
parité des capacités du transport C et de Java, ni la clôture de T172.

### Action courante — P36f2c — transport de la composition native

#### Écart à corriger

mixed_navigation.cpp sélectionne les modèles du profil, construit ses sources
Ground/Volume, ses deux liens, son incoming et son join ; puis enlève la sélection
avec withoutMovementSelection. L'ouverture native fournit désormais ces services.
Ce code de transport doit convertir et retenir les inputs, callbacks et rapports,
puis déléguer au même propriétaire natif, sans orchestration de graphe concurrente.
Le témoin mixed_parity.cpp assemble aussi ce graphe à la main : sa référence doit
consommer le DSL public plutôt que perpétuer le chemin retiré.

La surface mixed historique ne transporte que départ/arrivée et deux transferts.
Préserver ses consommateurs pendant la migration ne suffit pas à exposer les ports
arbitraires ou les compositions capturées. Ne pas annoncer la parité complète avec
cette seule étape. Les modèles hôtes non exposés restent une obligation distincte.

#### Principes acquis et audit requis avant implémentation

- Le C conserve seulement DTO/validation de mémoire étrangère, conversion, handles,
  confinement/réentrance, callbacks, publication et traduction d'erreurs. Le natif
  conserve résolution des rôles/durées, génération, join et séquence physique.
- Ne pas retirer le garde source avancée/catalogue. La configuration effective
  complète doit être conservée par la nouvelle ouverture, surcharges comprises.
- Les inputs raw sans profil doivent rejoindre le même service après construction
  d'une configuration/catalogue natifs cohérents ; aucun modèle/capacité ajouté
  implicitement. Les générateurs et propriétaires déjà existants restent communs.
- GroundSamplerProvider doit retenir le sampler et son corps/politique immuable,
  distinct du validator live et du snapshot remplaçable. Pas d'alias vers un RgnPlan
  détruit, ni de cycle entre owner de plan et source. Les géométries restent partagées.
- Les ports de réparation publiés viennent de sourcePorts(), dans l'ordre déclaré,
  pas d'un calcul C dépendant de la numérotation privée des enfants. Les incidents
  et changements restent ceux du publisher ; aucune preuve automatique ajoutée.
- Auditer les plafonds sourceBytes/sourceScratchBytes/inputBytes et leur sémantique
  avant de choisir le mapping. Tout stockage nouveau doit avoir une limite publique
  et un refus explicite, sans budget de secours ou augmentation cachée. Si un DTO
  public doit évoluer, faire évoluer probes/génération/consommateurs ensemble.
- Les appels statiques/réparables, orientés/non orientés, avec/sans smoothing et
  leurs receipts partagent la même préparation. Protéger les transferts n'autorise
  ni raccourci physiquement absent ni disparition de la sélection résolue.
- Les coordonnées suivent les contrats natifs et wire déclarés ; Volume local,
  Ground commun, bornes de rotation conservées. Pas de projection/snap implicite.

Sources primaires indépendantes consultées le 10 novembre 2026 :

1. [C++ Core Guidelines I.26 et R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
   motivent la surface C pour l'ABI et la gestion RAII derrière cette frontière.
   Ne prescrivent ni nos handles ni nos politiques de quotas.
2. [SEI CERT ERR59-CPP](https://wiki.sei.cmu.edu/confluence/spaces/flyingpdf/pdfpageexport.action?pageId=88046406)
   motive la traduction des erreurs avant de franchir une frontière d'exécution
   incompatible. Ne garantit pas qu'un callback étranger respecte son propre contrat.
3. [SWIG, C target](https://www.swig.org/Doc4.3/C.html) décrit conversions, wrappers
   et transport d'erreurs C/C++. Sert de référence pour la séparation binding/service,
   sans introduire SWIG, son état global d'exception ou des wrappers C++ concurrents.

Alternatives : conserver l'assemblage C maintient deux produits ; déplacer cet
assemblage en Java contredit U25 ; retirer le catalogue contourne U04 ; remplacer
les callbacks par une factory opaque retire les contrôles centraux. Préférer le
service natif et des adaptations de représentation. Les choix précis de DTO et
ressources doivent être consignés ici après audit, avant leur code.

#### Prochaine action concrète

1. Inspecter mixed_navigation, les entrées raw/profil/session, les owners Plan/World,
   les acquisitions de samplers, les caps et tous les consommateurs C/Java/Studio,
   builds, probes et scripts concernés. Lire les tests de parité et leurs hypothèses.
2. Fixer ici le mapping wire vers NavigationSourceComposition, les durées/clés et
   bornes, lifetimes et erreurs. Compléter les sources primaires pertinentes si un
   nouveau contrat public est nécessaire ; pas d'approbation d'architecture répétée.
3. Déléguer les ouvertures au service natif et retirer leurs branches redondantes
   lorsqu'aucun consommateur ne les utilise. Migrer aussi la référence native de
   parité ; ne garder aucun helper/fichier/registration mort.
4. Qualifier trois à cinq catégories : composition/sélection, ownership/epochs,
   ressources, frames et recherche/réparation/autorité. Consommateurs directs seuls,
   arbres existants Windows/Linux. Raccorder les capacités exposées à Java sans y
   copier les algorithmes ; ports arbitraires/contexte et modèles non exposés restent
   visibles tant qu'ils ne sont pas réellement disponibles et qualifiés.

#### Frontières et critères de fin

Pas de runtime ancien, nouveaux modèles d'actions hôtes du kernel, doubles owners
d'exécution, retry, faux succès, budget renouvelé ou contrôle physique affaibli.
UNKNOWN conserve l'autorité ; snapshot de planning, monde courant et sampler sont
distincts. Préserver contrats de stop/restart/admission, unités, concurrence et IDs.
Formatter --write puis --check sans compiler pendant write ; nommage via bases
existantes et non-parsés explicites. Commenter les optimisations avec complexités,
hypothèses/exclusions et mesures pour tout gain annoncé. Java : types qualifiés
seulement dans imports, bindings sur services natifs, intégrations hors modules core.

Réutiliser les builds, sans paquet/SDK/cache par tentative, ni campagne Studio/Paper
ou globale. Préserver steering utilisateur, Foxglove, licences, FlameGraph et inputs
utiles. Ne supprimer que les objets devenus inutiles après audit des consommateurs.

T172 conserve le grand chaînage natif et sa parité Java complète, modèles hôtes,
réalisations physiques et ressources. À chaque unité achevée, archiver dans docs/
contexte/décisions/sources/preuves, commiter/pousser puis remplacer entièrement le
bloc courant. Aucun journal de tâches closes ici. L'objectif global reste actif.
