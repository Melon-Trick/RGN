# Résolution bornée des chemins du garde Studio

ARCH-001, 18 octobre 2026. Le garde de frontières Studio dépassait sa limite
historique de30s sur WSL. Un profil isolé du même snapshot donne96,879s : les
résolutions répétées de préfixes filesystem dominent, pas le parcours des règles.
Le résolveur est maintenant possédé par un seul audit, avec cache des préfixes
POSIX et délégation au résolveur système pour les liens/erreurs. Windows conserve
son résolveur natif, appelé une fois par candidat distinct. Règles, diagnostics,
transitivité et délai30s ne sont pas affaiblis.

## Mesures et périmètre

| Observation | Avant | Après |
| --- | ---: | ---: |
| Profil isolé WSL, même graphe de travail | 96,879s | 10,696s |
| Appels à `Path.resolve` | 5460 | 3 |
| Appels système stat/lstat du profil | 80319 | 1993 |
| CTest Linux courant | timeout30,02s | 9,19s |
| CTest Windows courant | — | 1,99s |

Les profils sont une attribution isolée, pas le protocole comparatif des
benchmarks natifs ni une mesure d'accélération de la navigation. Le timeout
initial appartient à une campagne en échec56/57, conservée dans l'archive ;
ce correctif ne la transforme pas rétroactivement en réussite complète.

Le graphe profilé est celui du travail Studio gelé, y compris la composition de
guidance encore non intégrée : ses sources et empreintes sont des **entrées de
validation**, pas une livraison C++. Le contrôle indépendant des208 sources du
HEAD `a8b7c08e` donne les mêmes diagnostics vides avant/après. Les règles restent
un audit ciblé ; aucun score d'architecture globale ni conformité générale déduit.

## Contrat et complexité

`_snapshot_resolver` fournit un contrat statique `Callable[[Path], Path]`, détenu
par l'appel de `violations`. Les préfixes communs et les identités de fichiers sont
partagés entre inventaire et construction des arêtes. Une traversée `..` suit
d'abord la cible d'un lien ; il n'y a pas de normalisation lexicale qui ignorerait
le filesystem. Liens symboliques, cycles et erreurs gardent les résultats du
résolveur natif. Aucun cache global ni observation réutilisée entre deux audits.

C occurrences de candidats, D composantes au plus, P préfixes distincts : le
travail de métadonnées POSIX passe d'O(CD) à O(P), hors traversées natives de liens.
Le cache retient O(P) objets Path et O(L) représentations, L leur longueur totale,
au pire O(PD) ; la liste d'ancêtres utilise O(D) références et évite la pile Python.
Assemblage/hash des chemins, coût filesystem de chaque requête, lecture des textes,
parcours du graphe et destruction gardent leurs coûts propres. Le snapshot exige un filesystem stable pendant
l'audit, comme l'inventaire de textes préexistant. Pas de plafond RSS revendiqué.

## Quatre catégories de validation

1. Deux régressions rouges/vertes sur les consultations répétées :25→1 pour un
   header partagé,6→2 entre deux audits. L'inventaire et la recherche d'includes
   utilisent la même observation, puis la rafraîchissent à chaque appel.
2. 31 contrats Linux passent sans skip ;29 Windows passent et les deux tests de
   liens signalent explicitement la permission hôte indisponible. Couverture des
   dépendances transitives, alias relatifs, changement de cible entre audits,
   symlinks avant `..`, préfixe manquant conservateur, erreurs NUL/cycles et parité
   avec `Path.resolve`, dont1200 composantes. Le premier candidat récursif est
   remplacé : il échoue sur cette profondeur, l'itératif conserve le résultat natif.
   Le premier essai à600 composantes n'exposait pas cette limite ; son assertion de
   recette et le graphe HEAD déjà passant sont conservés séparément.
3. Les deux gardes CTest passent sur Windows et Linux via `development.py`, dans
   les builds configurés et sous les timeouts inchangés. Linux :9,19/0,85s ;
   Windows :1,99/2,14s. La dernière extraction du compteur de fixture est rejouée
   sur les31 contrats de chaque plateforme ; le résolveur de production est inchangé.
4. Les profils avant/après portent sur le même snapshot de travail ; le graphe
   HEAD est aussi contrôlé par l'ancienne et la nouvelle implémentation. Aucun
   code natif, ABI, défaut métier, règle de frontière ou workload natif modifié.

Les commandes, profils cProfile, logs, états négatifs, sources et manifestes sont
dans l'archive. Pour un retour ciblé, employer la policy `evidence/policy.json`
avec le scope `studio-boundaries-only` de `tools/test/development.py`. Les recettes
WSL conservent les rapports vivants sous `/tmp`, puis copient les artefacts terminés.
Pas de nouveau worktree ni de racine VCS d'IDE. ARCH-001 et PLAN-001 restent ouverts.

Archive vérifiée :[validation.tar.xz](validation.tar.xz), 281036 octets ;SHA-256 `93d10fa275c6e0d3983568a46142d1d5732c21f7049c5f1a04eeda468f6e64bf`. 695 entrées relues contre le manifeste. Aucun exécutable ou objet natif brut ajouté à Git.
