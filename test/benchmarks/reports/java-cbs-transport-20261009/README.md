# Propriété du transport Java CBS

9 octobre 2026, PLAN-001 / ARCH-001. Le rangement antérieur avait déplacé
`NativeCbsQuery` dans `internal.coordination.cbs` sans déclarer ce propriétaire
dans `internal-packages.json`. L’audit refusait ce fichier et ses huit
consommateurs : neuf diagnostics, malgré des compilations Java réussies.

Le propriétaire CBS est déclaré avec ses quatre dépendances directes : appels,
contrôle d’exécution, ABI et mémoire. Six packages consommateurs peuvent
emprunter ce transport : catalogues, formations, playback, réservations, trafic
et exécution de mouvement. Le codec partagé et la durée de vie synchrone du
ledger restent dans `NativeCbsQuery` ; aucun algorithme CBS ajouté à Java.
Le graphe reste acyclique et les dépendances inverses restent interdites.

## Trois catégories validées

1. Audit et injections de frontière : **13 tests** passent après deux refus
   avant correction. Le port et ses consommateurs sont reconnus ; les imports
   inverses depuis CBS vers ses six consommateurs restent refusés. Les onze
   anciens gardes, dont cycles, propriétaires inconnus, foundations et downcalls,
   sont conservés.
2. Profil `bindings` de `tools/test/development.py` : **7/7 CTest**, layout C/Java,
   parité déclarative, import style et configuration passent. Le refus initial
   d’audit est conservé ; aucune exception de nom de fichier ajoutée au garde.
3. Le même graphe Gradle passe `check`, `nativeTest`, Javadoc, Spotless, build
   et vérification de publication locale. Les classes compilées sont réutilisées.

Le premier lancement Java de coordination avait été arrêté par l’accès sandbox
au verrou Gradle hors workspace ; ce n’était pas une exécution FFM. Le rejeu
autorisé a ensuite révélé le vrai oubli de propriété. Les logs initiaux sont
conservés séparément des passes finales.

## Limites

Cette correction porte sur la carte de transport et son garde. Elle ne modifie
ni Java métier, ni ABI, ni les résultats CBS, et ne qualifie pas les trois grands
retours EES. La correction native de bande de contact est validée dans une
unité séparée ; son diff de travail était présent dans les métadonnées du run.
ARCH-001 reste ouvert pour l’audit transversal.

`red-policy.log` et `green-policy.log` reproduisent l’avant/après ; la politique
de référence est conservée comme entrée de regression. `development/` contient
les logs et le reçu du profil final ; `initial/` les deux refus distincts.
