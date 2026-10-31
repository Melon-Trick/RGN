# Feedback ciblé du port d’intention pilotée

Parent `3a70d398`,31 octobre2026, ARCH-001.

Le scope permanent `driven-intent-selection` du runner racine sélectionne seulement
`driven-motion`, `driven-motion-api`, `movement-controller` et `lab-physics-branch`.
Il n’active ni Java ni Python. Il rend le rejeu du port privé explicite sans
recomposer une politique temporaire ou lancer une campagne de coordination.
Toutes les entrées précédentes du JSON restent identiques, comparaison au parent.

```text
python tools/test/development.py --build <arbre-existant> --scope driven-intent-selection
```

Seul le module `test_development_scopes.py` est exécuté sur chaque OS :15 tests
passants, dont le nouveau garde des quatre consommateurs. Les deux plans CLI
retournent exactement la sélection attendue. Ces plans n’exécutent pas les tests
natifs ; leur [qualification précédente](../terminal-intent-selection-20261031/README.md)
reste distincte. Aucun build Native, Java, Studio ou benchmark ajouté à ce lot.

Le rouge propre Windows utilise la politique du parent et échoue uniquement sur
le scope absent. Les premiers essais avec le temporaire système du sandbox ont
aussi deux refus Windows d’écriture/nettoyage ; ils restent conservés comme
échecs de harnais. La qualification fournit un temporaire possédé sous son scratch,
sans modifier le comportement de production ou les tests pour masquer ces refus.
Le wrapper de validation, ses commandes, sources, logs et plans sont archivés.

Les sources de la politique, de son test et du guide correspondent aux deux
cohortes qualifiées. Aucun gain de latence, nouveau passage physique ou audit
global déduit. ARCH-001 reste ouvert ; compteur128/222 inchangé.

Scratch borné4 Mio, sans copie SDK/binaire ; archive vérifiée avant suppression
des seuls fichiers possédés. Les builds configurés et références restent intacts.
