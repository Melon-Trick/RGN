# PLAN-001 — formations étendues et limites conservées

Le profil `formation-scale` passe ses quatre suites Studio : déformations
historiques à 8/16 membres Ground/Volume, groupes compatibles, tiers mobiles
réservés et nouveau passage Ground à 24 membres aller-retour. Même physique,
mêmes corps, budgets et ouverture de 1,60 m ; grille restaurée à l'arrivée.
Les contrôles portent sur les positions exécutées, les paires balayées,
accélération/jerk, persistance et correspondance exacte prévision/exécution.

24 Ground : **37,37 s / 44,58 s simulées**, 732 298 / 927 802 vérifications,
3,49 / 3,73 Mio retenus. Les ralentissements de réorganisation restent visibles
sur la figure ; aucune optimalité temporelle n'est annoncée.

![24 membres Ground](24-ground.png)

## Diagnostic non résolu

La sonde étendue teste les huit combinaisons 24/32, Ground/Volume, aller/retour.
Elle reste à **2/8**, retourne 1 et son `diagnostic.json` reste négatif.
Elle est distincte du profil validé : aucun de ses six échecs n'est compté comme
succès, ni masqué par un `WILL_FAIL` ou une tolérance augmentée.

| Cas | Résultat observé |
| --- | --- |
| 24 Ground aller/retour | Arrivée physique et grille restaurée |
| 24 Volume aller/retour | Refus terrain, étapes 2/1, agents 23/11 |
| 32 Ground aller | Refus terrain, étape 5, agent 29 |
| 32 Ground retour | Échec pendant la préparation initiale |
| 32 Volume aller | Refus terrain, étape 2, agent 23 |
| 32 Volume retour | Échec pendant la préparation initiale |

Ces derniers cas n'établissent pas encore qu'une formation de cette géométrie
peut traverser la salle choisie : distinguer les entrées impossibles d'une
recherche de déformation incomplète reste à faire. Cette preuve ne clôt pas
les grandes formations ni les capacités mixtes de PLAN-001.

Les rapports exposent maintenant `failed_agent` et `failed_frame`. Un échec du
runner initial est conservé avant export ; il ne produit plus une erreur trompeuse
« scène a changé ». Le contrat des rapports et clang-tidy passent. L'audit de
duplication n'ajoute aucun groupe substantiel sur les fichiers changés ; ses
213 erreurs de parsing historiques interdisent d'affirmer zéro duplication globale.

Rejeu du profil validé : `python tools/test/development.py --scope formation-scale`.
Rejeu complet, volontairement négatif :

```powershell
build/Windows/native-dev/tools/editor/beyond-the-stars.editor-moving-deformation-corpus-tests.exe test/fixtures/recast-v1.6.0/dungeon.obj build/formation-diagnostic --large
```

`validation.zip` retient les scènes, CSV natifs, rapports, commande et journaux
des deux campagnes. La figure est produite par `tools/visualization`, puis inspectée.
