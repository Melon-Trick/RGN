# Sélection Bash des sources Engine — ARCH-001

Correctif distinct de la relocalisation Studio. Le script Bash du formatter
conservait trois préfixes `native/` après le déplacement Engine. Il omettait
ainsi les sources du SDK ; l'équivalent PowerShell suivait déjà leur propriétaire.

Seuls ces trois préfixes sont réconciliés avec `modules/rgn-engine`. Sélection
des sources possédées, exclusion des implémentations importées, exceptions
partagées, headers générés, rapports et options du formatter restent les mêmes.
Aucun formatter n'est lancé et aucun fichier C++/Java n'est modifié.

`check.py` rejoue le programme AWK réel sur les chemins C/C++ du commit source
conservé dans `evidence.json`. L'ancien sélecteur retrouve l'omission ; le
sélecteur corrigé sélectionne les2094 fichiers de la référence PowerShell.
La différence ne contient que des sources Engine, sans suppression d'ancien
input. La reproduction reste indépendante d'un futur déplacement de Studio :

```sh
python3 -B test/benchmarks/reports/engine-bash-format-owner-20261030/check.py
```

`result.json` conserve les comptes et l'empreinte de l'entrée qualifiée. Aucun
build, cache SDK, profil, campagne de navigation ou scratch persistant n'est créé.
Le helper reste propriétaire de la sélection du formatter ; ses deux adaptateurs
respectent le même contrat de fichiers et d'exclusions. ARCH-001/LINT-002 restent
ouverts pour leur périmètre global. Remaining128/222 inchangé.
