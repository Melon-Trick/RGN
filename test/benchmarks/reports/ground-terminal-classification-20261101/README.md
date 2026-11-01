# Deux refus de préparation terminale

1er novembre 2026, ARCH-001/KIN-001 ; audit du résultat `ec5b8cb9c`.
Correction documentaire, aucun comportement ni seuil modifié.

| Traces existantes, par OS | Parent `31bfbf5b9` | `ec5b8cb9c` |
| --- | ---: | ---: |
| Allers-retours terminés | 42/48 | 46/48 |
| Refus du pas piloté | 5 | 0 |
| Refus de préparation terminale | 1 | 2 |

Le rapport précédent attribuait à tort le dernier refus de `barrier-linear-2`
au support. Sa trace le situe en préparation terminale au retour, après1107
updates ; `barrier-natural-9` refuse à la même étape, à l’aller après297 updates.
Sur chacun, la famille constante refuse les limites dynamiques (cause3), puis
la famille linéaire refuse le certificat terminal (cause5). Le résultat composé
conserve volontairement la première cause : ce fait ne décrit pas la seconde
famille. Aucun refus du pas piloté ne subsiste dans ces48 essais sur chaque OS.

[classification.json](classification.json) conserve les étapes, sources et
événements des familles pour chaque refus des deux références et des deux OS.
[verify.py](verify.py) relit leurs archives déjà retenues, vérifie la taille et
SHA-256 de chaque entrée utilisée, puis compare ces faits au fichier publié :

```powershell
python -B -X utf8 test/benchmarks/reports/ground-terminal-classification-20261101/verify.py
```

Les archives originales sont réutilisées, sans recopier les traces ou les
binaires. Ce contrôle documentaire ne relance aucun test natif. Il ne prouve
ni infaisabilité, ni qualification physique générale ; compteur128/222 inchangé.
Suite : examiner la commande de repos et sa réponse physique effectivement
rejouée, en conservant les limites natives, le support et le repos exact final.
