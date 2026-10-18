# Préparation des plans Studio sous contrat — 18 octobre 2026

La transaction existante au repos dépend désormais du port privé
`IArrivalPlanPreparation`. La composition choisit explicitement l'implémentation
stateless `RestedEndpointPreparation`, dans son propre fichier. Le coordinateur
conserve éligibilité, permission, capture, freinage, révisions/stamps et publication
de groupe. La préparation construit uniquement un résultat temporaire ; elle ne
modifie aucun acteur et ne publie ni pose ni arrivée.

Ce lot prépare la composition de guidance. Il **ne permet pas encore** de guider
les membres hors de leur région et ne détourne pas `allowRestedRetarget`.
Les blocages Ground restent ouverts.

## Contrat, propriété et coûts

Le port reçoit une configuration par valeur avant tout callback, un acteur et
des données sources empruntés, la sous-région sélectionnée, le ledger existant et
son compteur de pic. Les refus et exceptions laissent le résultat partiel sous
RAII ; seuls les succès complets sont installables après les gardes communes.
Les copies du port sont interdites et la stratégie empruntée doit rester vivante
pendant la durée de son propriétaire. Le défaut intégré est stateless et statique ;
le coordinateur reçoit sa dépendance, sans recherche de service global.

Le terrain est retenu indépendamment du plan source. L'ordre de destruction
contrôleur/lease d'identifiants est conservé. La mesure du pic est transmise
explicitement au préparateur pour observer le chevauchement des temporaires.
La configuration déplacée dans le port possède la même valeur copiée avant les
oracles ; aucune lecture tardive des réglages de l'appelant n'est nécessaire.

Le dispatch ajoute O(1) par préparation, donc O(p) sur p membres préparés,
sans modifier l'ordre asymptotique du traitement. Les copies de I identifiants,
la préparation de P points, fitting, allocateurs, callbacks et destruction gardent
leurs propres coûts. Les commentaires ne présentent pas ces opérations comme O(1).
Mesure GCC13 Linux x86_64 : propriétaire144→152octets, enregistrement préparé
808→808octets. Cela ajoute une référence par propriétaire, aucun champ par acteur
ou membre préparé. Ce sont des sizeof, pas une mesure des classes d'allocation
ni une borne RSS. Aucune amélioration CPU revendiquée.

## Cinq catégories de preuves

1. **Préservation des responsabilités** : 14 corps de méthodes du coordinateur
   sont identiques après retrait des commentaires/espaces. Le corps déplacé est
   identique après les substitutions explicites de paramètres, la capture de
   configuration par valeur et le compteur de pic. Les champs du résultat
   préparé sont identiques. Les mappings sont conservés, sans prétendre que le
   nouveau dispatch est un objet binaire identique à l'ancien.
2. **Substituabilité et propriété** : refus noPath/cancelled/budgetExceeded au
   premier et second membre, exception d'allocation après préparation partielle,
   reprise du même propriétaire, permission désactivée et configuration modifiée
   par callback. Aucun préfixe de groupe installé sur refus, freinage restauré
   dans ces cas et ledger libéré. Les tests historiques de publication,
   rétention, 64 publications/128 remplacements, prévision36variantes et profils
   étendus restent conservés. Le nouveau test de configuration vérifie aussi
   un contrôleur natif valide, non installé, et la libération de sa charge.
3. **Compilateurs et revues** : neuf CTests Windows passent, avec build
   CMake courant et replay Studio, frontières/guard, configuration, baseline
   numérique, rapports et support. Les deux unités propriétaires et la fixture passent
   sous GCC13 et Clang22, puis ASan/UBSan partiels ; les autres archives SDK et
   dépendances restent non instrumentées. Trois unités et leur contrat privé
   passent clang-tidy strict sans nouvelle suppression. Les premières erreurs
   d'includes/règle des membres spéciaux restent dans l'archive. Le défaut GCC
   hérité du helper terminal est corrigé dans un [lot distinct](../terminal-preview-defaults-20261018/README.md).
   Le dernier ajustement d'indentation conserve chaque ligne hors blancs initiaux ;
   le propriétaire est reconstruit et son contrat rejoué, sans répéter la campagne.
4. **Consommateurs** : douze configurations du replay existant, trois échelles
   ×deux poses ×deux ordres, trois agents par configuration. Sous Linux, un warmup
   pour référence et candidat, puis huit séries référence/candidat/contrôle : 26 invocations du replay,
   soit312exécutions des12configurations, mêmes36arrivées par invocation.
   Tous les champs des rapports, dont scènes/réglages, traces, états, pas,
   publications et mémoire retenue, sont identiques hors six chemins de timers
   CPU explicitement enregistrés. Aucun timer de configuration ou de simulation
   n'est supprimé. Les scripts et rapports bruts sont conservés.
5. **Coût borné** : les deux exécutables sont figés et lancés depuis le même
   répertoire Linux. Politique du framework existant : huit séries, un warmup,
   limite10%, jitter5ms et contrôles de référence. Résultat aligné :
   5267,86→5292,36ms, contrôle5256,48ms ; non-régression dans ce périmètre,
   aucun gain CPU attribué au refactoring. Le premier essai, référence sur NTFS
   et candidat sous Linux, est conservé et écarté pour attribution de performance.

Linux utilise le build configuré courant comme modèle de compilation/link, puis
une copie de son archive Studio où seuls les deux objets propriétaires sont
remplacés. Les exécutables de contrat et du reporter sont liés à cette copie.
Le SDK/deps existants restent des entrées figées et identifiées : ce n'est **pas**
une nouvelle reconstruction complète du SDK Linux. Les binaires sont gelés hors
Git avec SHA ; aucun worktree ni VCSRoot supplémentaire n'est créé.

Les sept artefacts Windows C ABI/layout/FFM/JAR du lot public précédent restent
bit-identiques. Il ne s'agit pas d'une nouvelle exécution FFM. Aucun ABI public,
mode, défaut, plafond ou règle Java n'est changé ; le baseline numérique passe.
Les21benchmarks natifs ne sont pas rejoués pour cette extraction Studio ; aucune
nouvelle qualification globale ni flamme de solveur n'est annoncée.

## Figure et limites

![Observations natives avant et après extraction](comparison.png)

Figure inspectée : mêmes axes et positions, région initiale grise pointillée,
sous-régions vertes, positions finales foncées. Linux, échelle1, pose/ordre
initiaux, trois agents déjà dans la région et préparation2097152octets. Les
3/3arrivées en un pas qualifient cette transaction au repos, pas le guidage des
grands cas ni la physique d'un hôte externe.

Prochaine action : intégrer la vraie préparation de guidance avec permission
distincte, observations fixes retenues et certification du fitting partagée avec
le noyau natif, puis valider les cas hors région. Réutiliser les gardes et la
publication ; ne pas recopier le cycle de freinage et ne pas ajouter de stratégie
inutilisée. Deux capsules lentes, autres contre-exemples Ground, corps mixtes,
physique hôte et autres chantiers restent ouverts. PLAN-001/ARCH-001 restent partiels.

Reproduction : `windows_r5.ps1`, `linux_final.py`, `verify_extraction.py`,
`paired_replay_aligned.py`, `measure_layout.py` et `render_evidence.py`, avec les
politiques et commandes exactes de l'archive. Les premiers échecs d'environnement
MinGW et de nom du garde CTest ne sont pas effacés. L'archive conserve aussi
l'essai de stockage non aligné et son verdict brut ; le rapport aligné est la
preuve de non-régression retenue.

[Archive vérifiée](validation.tar.xz) : 1109520 octets ;
SHA-256 `39a6c6eb4364f369e571223444bd42d722ad61f2564cd941b9c786c71d4b50f1`. Les 3388 entrées sont relues
et vérifiées par manifeste ; aucun objet ou exécutable brut n’est ajouté à Git.
