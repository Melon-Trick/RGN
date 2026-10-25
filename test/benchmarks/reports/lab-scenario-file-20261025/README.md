# Le rejeu Lab remplace correctement son scénario capturé

REG-002/ARCH-001, 25 octobre 2026. Le deuxième lancement Windows vers un
répertoire existant refusait `copy_file(overwrite_existing)` avec `File exists`,
avant toute navigation. Le test permanent reproduit ce refus avec l'ancien
corps, sans seconde copie du SDK ni changement de compilateur.

La capture possède maintenant un contrat d'I/O privé au Lab : chemins fournis
par l'appelant, copie exacte, remplacement explicite, refus de copier l'entrée
sur elle-même et erreur système conservée. Le consommateur délègue cette
opération ; il n'ajoute ni suppression, ni retry, ni nouveau dossier implicite.
Le backend Windows utilise la [copie Unicode documentée, avec remplacement](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-copyfilew).
Linux conserve `std::filesystem::copy_file`. Aucun code de navigation, ABI,
algorithme Java ou plafond ne change. Cette copie n'est pas une publication
atomique et ne promet pas la conservation de l'ancienne destination en cas de
disque plein/écriture partielle ; l'erreur est rendue à l'hôte.

## Cinq catégories

1. **Régression et octets** : création puis écrasement répété, destination
   initialement plus longue, octet NUL et CRLF, erreur précédente réinitialisée.
   L'ancien corps refuse le deuxième écrasement ; le nouveau contrat passe.
2. **Identité et chemins** : chemin Unicode, source modifiée, chemin identique,
   alias lexical et hard-link. Les copies du même fichier refusent sans tronquer
   l'entrée. Pas d'identification fondée sur les champs `stat` défectueux.
3. **Erreurs** : source absente/répertoire, destination répertoire/parent absent,
   entrée préservée. Windows couvre aussi destination en lecture seule et
   handle interdisant l'écriture, avec codes système attendus et sans retry.
4. **Consommateur réel** : quatre parcours par OS, deux scènes différentes
   rejouées deux fois dans **le même répertoire**, toutes les attentes physiques
   conservées ; capture égale aux octets d'entrée après chaque lancement. Une
   entrée située exactement à la destination refuse avec code 2 et reste
   intacte. L'archive native est identique avant/après chaque campagne.
5. **Outillage et revue** : contrat CTest autonome Windows/Linux via le scope
   `lab-scenario-file`, sans SDK/Jolt ; neuf tests de composition des scopes.
   Revue stricte du propriétaire, de la fixture et du consommateur. Les premiers
   refus de compilation/temporaires sont séparés des passages fonctionnels.

```text
python tools/test/development.py --scope lab-scenario-file --build build/Windows/editor
python test/benchmarks/reports/lab-scenario-file-20261025/verify.py
python test/benchmarks/reports/lab-scenario-file-20261025/verify.py --check-source
```

Les producteurs figés utilisent le CMake du cache ; les rapports vivants WSL
sont sous `/tmp`. Sources, commandes, résultats et négatifs restent dans
`evidence.zip`. Aucune nouvelle campagne Recast/Java/benchmarks : l'archive
native reste identique et le changement porte seulement sur l'I/O du Lab.
Les 89 scopes antérieurs conservent exactement leurs sélections. La première
reconfiguration Linux coûte 669,69 s ; la construction combinée finale 66,71 s.
Ces durées d'outillage ne mesurent pas une requête de navigation. Le contrôle
de sources conserve les octets exécutés dans l'archive et tolère seulement la
normalisation CRLF/LF imposée par Git pour les fichiers texte.
L'archive fait 439 983 octets ; après vérification, 1 671 903 octets de traces
brutes Windows et 1 903 637 octets de quatre scratchs Linux clos sont retirés.
Les reçus conservent chaque membre et empreinte ; les builds restent réutilisés.

Ce défaut est **distinct** du remplacement atomique Studio
`permission-roundtrip.json`, dont la cause historique reste inconnue et la
case ouverte. Les quinze variations sur seize, le contrôle temporel world-state
inconclusif et les autres parcours de `remaining` gardent leurs limites.
Le producteur visuel du lot précédent force LF pour conserver ses octets après
checkout Windows ; son archive de preuve n'est pas réécrite.
