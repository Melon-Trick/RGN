# Publication des rapports Windows — 22 septembre 2026

La campagne comparative des états multi-domaines a été interrompue lors du
remplacement de `regression.tmp` par `regression.json` : `WinError 5`, accès refusé.
Elle avait validé les 144 tests de référence, les 163 tests candidats et les 21
contrats historiques ; six mesures comparatives étaient terminées. Ce passage
reste **refusé**, conservé intégralement dans [evidence.zip](evidence.zip).

Un test ouvre le rapport avec `CreateFileW` sans partage de suppression. L'ancienne
publication échoue ; la nouvelle attend brièvement la libération du lecteur puis
remplace le fichier atomiquement. L'ancien JSON reste complet pendant le verrou.

La reprise ne couvre que les erreurs Windows 5/32/33 du renommage : huit tentatives,
1,27 seconde de pauses au maximum. Un verrou permanent échoue encore ; les autres
erreurs disque ne sont pas relancées. Aucun benchmark, seuil ou verdict n'est modifié.

Avant correction : deux des trois nouveaux tests échouent. Après correction :
**48/48 tests du framework**, y compris les mutations historiques. Le premier
lancement général, sans CMake dans PATH, est conservé également ; la reprise
avec le CMake installé réussit. Aucun résultat Linux n'est revendiqué pour le test
Win32, explicitement ignoré sur les autres systèmes.

```powershell
python -m unittest discover -s tools/test -p 'test*regression*.py' -v
```

La campagne native sera rejouée dans un nouveau répertoire après ce correctif
d'infrastructure. La dette d'horloge REG-002 reste ouverte.
