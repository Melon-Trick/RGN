# Graphe de sélection CBS et rétention injectée

ARCH-001 / PLAN-001, **6 octobre 2026**, référence `7f8e4d4a`.
L’historique mélangeait adjacency, parcours des triangles et représentation
des identités. Le graphe/traversée est maintenant unique, derrière le contrat
stateless `CbsPairCycleIdentityRetention`. La stratégie en mots possède le
ring et sa politique d’étendue ; la façade existante garde ses consommateurs.
Le framework partage le codec de deux mots uint32, utilisé par graphe et ring.

La composition courante garde la même stratégie en mots. Ce lot ne sélectionne
pas encore la présence du cache. Les préfixes refusés restent absents, chaque
identité contient ses six champs complets ; Source8 octets et PMR sont conservés.
Les métadonnées ne constituent aucune borne : les probes payées restent requises.
Default construction noexcept est exigée par les deux contrats consommés dans
ces opérations noexcept, avec deux politiques throwing refusées rouge/vert.

## Cinq catégories

1. **Contrats/substitutions** : 32 256 requêtes d’un modèle booléen indépendant
   sur deux politiques, cinq refus structurels de rétention, résultat trop court
   refusé ; extent cinq refus structurels, trois résultats invalides et2 050
   cellules/canaries. SIZE_MAX refusé avant/après ; deux constructeurs throwing
   auparavant admis par les contrats sont maintenant refusés. Ancien historique
   491 584 contrôles /16 capacités /deux propriétaires /deux backends exact ;
   tailles de Source et flags/certificats restent conservés.
2. **Framework/portabilité** : 1 024 valeurs/offsets du codec, readonly/mutable,
   bits64, ordre low-first et canaries. Clang22/Linux et GCC13/Windows stricts
   donnent les mêmes sorties ; ASan/UBSan ciblés passent. Framework1/CBS11
   passent, puis CBS11 final après réparation du shadowing de la fixture.
   Sources/refus initiaux gardés ; le template de préfixe évite le shadowing.
3. **Consommateurs actuels** : Recast18 avec mondes édités/deux directions,
   coordination35 et Java Gradle nativeTest/Javadoc/publication passent. Dix
   scènes Studio rejouées : tous les champs non temporels sont exacts, scratch
   compris ; deux12 arrivent et huit24 restent au million de contrôles. Studio
   GCC13 Release réel compile ; run.ps1 via launcher3/3 passe. Capture terrain,
   acteur et contrôles inspectée ; graphique des dix deltas0 inspecté.
4. **Ressources/temps contrôlés** : référence library/headless reconstruite
   par substitution d’un objet, exactement identique aux SHA enregistrés7f8e4d4a.
   Les binaires du refactor diffèrent, donc le comparatif est exécuté :19 des20
   benchmarks identiques ; navigation-engine absolu et huit rounds de contrôle
   passent. Huit catalogues2/16/64/128 dans les deux sens passent ressources,
   timing de process et natif. Le garde de constructeur final produit les mêmes
   binaires natifs ; les preuves larges restent liées à ces binaires, sans rejeu
   inchangé supplémentaire. Aucun gain CPU/mémoire totale/global revendiqué.
5. **Architecture** : contrat consommé, graphe/parcours commun, ring dans sa
   stratégie et codec technique sans navigation. Trois unités réelles passent
   l’analyse stricte ; moteur de sélection ≤6, ring/admission ≤4, fixtures
   nouvelles≤10, moteur CBS22 inchangé. Aucun pool, callback retenu, mode public,
   ABI ou algorithme Java ajouté. Façade conservée après découverte des usages.

Les onze tickets restent ouverts. Les essais fixes+576/+552 et autres refus
historiques ne sont pas compensés. Prochaine action : essai privé de la politique
de présence exacte du cache dans ce moteur partagé, gardes originaux d’abord.
Les résultats de quota ne prouvent pas l’infaisabilité géométrique ; le graphe
d’indices est borné par la largeur uint64, les cas non couverts déclinent.
Architecture globale, autres domaines/distributions/plateformes, Ground/GPU et
cas streaming historiques restent ouverts dans le suivi propriétaire.

Archive CRC et SHA par entrée vérifiés : commandes, versions, scénarios,
rapports, sources et refus conservés. Les objets/bibliothèques/exécutables sont
exclus. Feedback via DEVELOPMENT.md ; comparatifs via NATIVE_REGRESSION.md.
