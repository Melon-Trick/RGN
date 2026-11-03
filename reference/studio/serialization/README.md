# Clés persistées de Studio

[keys.json](keys.json) est le catalogue des noms de champs des formats Studio :
scènes, acteurs, formations, politiques, dynamiques et rapports. Chaque format
déclare ses consommateurs et conserve son espace de noms. Deux champs homonymes
de formats indépendants ne deviennent pas un même concept métier.

Les codecs lisent et écrivent les constantes `char[]` générées sous
`src/serialization/keys/`. Le consommateur Python des résultats utilise les noms
du même format de rapport via `campaign/serialization_keys.py`. Ces constantes
ne contiennent ni réglage, ni valeur par défaut, ni algorithme. Aucun catalogue
Java de scènes Studio n'est ajouté : les bindings Java restent indépendants.

Pour changer le catalogue :

1. Modifier le format propriétaire dans `keys.json` et ses consommateurs.
2. Exécuter `python modules/rgn-studio/serialization/catalog.py`.
3. Exécuter `python modules/rgn-studio/serialization/catalog.py --check`, puis le
   contrat CTest `rgn.editor-serialization-keys` et les contrats des codecs concernés.
4. Pour une modification du nom sauvegardé, traiter explicitement la compatibilité
   et le schéma ; conserver un attendu de test littéral indépendant du catalogue.

Les 19 macros Nlohmann dérivent 152 noms depuis leurs membres C++. Le catalogue
en garde la déclaration et le garde refuse une dérive non revue. Les visiteurs
de `dynamics_fields.h` et le catalogue `layer_catalog.h` restent les propriétaires
partagés de leurs champs ; leurs chemins sont référencés dans le catalogue.
La clé stable `LayerDefinition::key` est indépendante du libellé `label` : les
anciens noms sauvegardés restent inchangés lorsque la présentation évolue.

Le payload de rapport `dynamicsFrameJson` ajoute un `step_receipt` optionnel :
origine numérique native et certificat optionnel (`domain`, `source`, `revision`).
Les six noms appartiennent au format `dynamics`. L'absence n'invente pas de reçu ;
les anciens champs et scènes restent inchangés. Le reçu décrit le producteur de
ce payload, y compris dans une capture historique ou un candidat refusé ; il
ne certifie aucun contact et n'autorise pas à rejouer un mouvement.

Les états et modes fermés utilisent leurs enums et catalogues de valeurs existants.
Les chaînes comme `"cbs"`, `"priority"` ou `"fixed"` sont des **valeurs** du
format, distinctes des noms de champs. Les identifiants extensibles de plugins,
les messages, chemins, labels UI et noms ABI conservent leurs contrats propres.
Ne pas les remplacer par un enum global. Les causes connues des rapports appartiennent à
`RunFailureKind` et son catalogue propriétaire `reporting/run_report.cpp` ;
`RunFailureCode` possède aussi les codes externes inconnus sans les normaliser.
Le rapport écrit leur nom stable ; la continuation utilise le prédicat typé,
indépendamment du texte explicatif. Les producteurs d’action extensibles gardent
leur diagnostic texte et passent par cet adaptateur au moment de publier le rapport.

Le garde contrôle génération, consommation des clés, accès JSON directs et
champs issus des macros. C'est un garde lexical borné ; la compilation et les
rejeux de compatibilité restent nécessaires. Un ancien header généré qui ne
correspond plus à un format fait échouer le contrôle et doit être retiré.
