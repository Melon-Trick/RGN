# Admission initiale : comparer les entrées capturées

Référence `ae3583e9fd598e27a61182bf99631bcd2d1ebd8f`, 21 octobre 2026.
PLAN-001 / ARCH-001 restent partiels ; aucun des neuf grands refus Ground clos.

## Correction et architecture

Une préparation privée peut corriger la vitesse préférée demandée. À son premier
pas, l'admission explicite comparait cette entrée vivante à la **sortie corrigée**
du certificat. Une demande inchangée devenait ainsi `stale` ; inversement, une
mutation vers la sortie pouvait passer cette comparaison.

Le prédicat de read-set `unchangedPreparation` appartient au souspackage natif
`motion/avoidance/intents`, derrière son contrat interne de validation. Il partage
les vérifications limites/observations/sources entre complétion différée et
admission initiale. L'admission sélectionne ensuite les commandes certifiées,
puis conserve la certification physique et la publication atomique existantes.
Les suffixes après le premier pas gardent leur contrat distinct d'alignement sur
la prochaine commande. Aucun algorithme Java, nouveau mode, stockage, allocation,
réglage ou changement ABI n'est ajouté ; ABI 1.137 et schéma Studio 10 conservés.

Le commentaire d'implémentation distingue le coût propre O(N+I), N acteurs et I
identifiants de contrôleur, de celui des callbacks d'observation/terrain ; stockage
supplémentaire O(1). Il s'agit d'une correction de contrat, sans gain CPU revendiqué.

## Cinq catégories de vérification

1. **Rouge/vert et variations.** Le client C++ corrigé échoue sur le SDK complet
   gelé puis passe sur le candidat. 24 cas combinent trois échelles, deux axes,
   deux ordres et une préférence inchangée/modifiée. Les deux cas C et deux cas
   Java FFM reproduisent le même défaut ; changer l'entrée vers la sortie reste
   refusé sans publication. La fixture translatée conserve la réserve numérique
   existante : son premier écart trop petit a été corrigé dans le test seulement.
2. **Consommateurs historiques et corpus externe.** Linux : 43/43 CTests passent,
   dont Recast initial/édité dans les deux directions. Windows : premier passage
   41/43, délais dépassés sur `undulating-links` (600 s) et
   `editor-crowd-smoothing-2` (180 s). Contrôles séquentiels référence/candidat
   aux mêmes limites : Recast 364,42/383,62 s ; lissage 157,25/141,72 s,
   tous passants. Les 36 rapports complets de lissage conservent chaque fait
   hors télémétrie CPU, configuration comparée avant filtrage ; journal Recast
   identique octet par octet. Le premier échec reste conservé : 41/43 dans cette
   campagne, puis deux rejeux isolés, sans prétention de gain CPU sur ces paires.
3. **Transports et publication.** Windows : huit gardes ABI/configuration/Java,
   Gradle `check`, `nativeTest`, `build`, `verifyPublication` passent. Linux :
   même graphe Gradle/publication passant après les 43 contrats. Pas de compilation Java indépendante après
   Gradle. Les commentaires publics distinguent entrée capturée et sortie corrigée.
4. **Revue et mémoire.** Cinq unités, référence/candidat : 30 étapes Clang 22,
   tidy strict et cognition passent. `adoptPrepared` 14→15, complétion 12→12 ;
   nouveaux helpers/fixtures ≤25. `captureIntentPreparation` reste à 47, corps
   normalisé inchangé : dette ARCH-001/PLAN-001 conservée. Memcheck : zéro erreur,
   zéro fuite, 6 646 + 1 237 allocations toutes libérées ; périmètre natif/C,
   sans prétention de mémoire globale Studio/Jolt.
5. **Anciens benchmarks.** Les 21 contrats absolus passent pour les deux SDK
   complets ; workloads, baselines et objets clients inchangés. Vingt binaires
   sont identiques. `avoidance`, seul binaire modifié, passe les métriques exactes
   et huit paires alternées avec huit contrôles référence : médianes
   64,907→62,449 ms, contrôle 64,315 ms, plafond original 71,397 ms
   (10 % ou 5 ms). Non-régression dans ce périmètre, sans gain CPU global revendiqué.

## Références et reproduction

Les archives natives complètes ont été gelées avant la modification : Windows
`69548113de1892ce8b83bdee127b59157fde67055193ca7a9f7ccc3aaf1deed5`, Linux
`29fab13804b8828ac839458adb3c4386e73da1ec08cc24ebc08f46080a9460b1`.
Les clients sont reliés à l'archive entière ; aucun remplacement d'objet interne
du SDK. Le véritable DLL témoin `reference-core.dll` est relié aux transports C
inchangés et au SDK ancien entier. `java-reference-sdk-valid.log` est le rouge
FFM. Le premier fichier nommé `reference-librgn_c.dll` avait déjà été reconstruit
avec le candidat ; son passage `java-reference-valid.log` est un vert préliminaire,
jamais une preuve de référence rouge. Recettes et distinction sont conservées.

Extraire `evidence.zip` dans un nouveau répertoire local. Les chemins absolus des
recettes décrivent l'environnement mesuré ; les archives binaires, non versionnées,
doivent être conservées localement ou reconstruites au commit indiqué. Le manifeste
vérifie les sources normalisées LF et chaque entrée brute de l'archive.

```sh
python test/benchmarks/reports/prepared-initial-admission-20261021/verify.py --current
python tools/test/development.py --scope motion-plan-admission --scope bindings --build build/Windows/editor --publication
```

Cette commande développeur ne remplace ni le corpus externe ni la campagne élargie
et les mesures conservées. Sous Linux, utiliser l'arbre headless configuré.

## Témoin visuel et limites

![Même entrée, correction certifiée admise](initial-admission.png)

Bleu : mobile/sortie certifiée ; gris : voisin fixe ; rouge : entrée demandée
ou référence refusée. Positions et vitesses viennent du vrai port C++ public,
avec les mêmes entrées pour les deux SDK. Prévision réussie dans les deux cas :
`stale` sans mouvement avant, `forecast` et 0,296296 mm publiés après, pas
16,666668 ms ; état complet du voisin fixe inchangé. Vue XY à échelle égale,
vitesses XYZ sur un même axe. Le renderer optionnel
`tools/visualization/render_initial_admission.py` consomme les deux JSON témoins ;
image générée et inspectée. Ce dessin ne remplace pas un certificat de collision.

Le diagnostic privé glissant sur 64 acteurs n'est pas une livraison Studio :
18/64 arrivées en 3 600 images, aucune admission périmée, mais 13 913 654 pas de
prévision cumulés et 76 539 977 contrôles. Ses plafonds sont par appel, distincts
d'un grant collectif unique. 45 des 46 acteurs restants terminent au repos ;
ce témoin ne démontre pas de progression générale. Il justifie la correction du
port, sans qualifier une nouvelle stratégie de récupération ou clore Ground.
