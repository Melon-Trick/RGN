# Diagnostic de sauvegarde Windows — 18 septembre 2026

Pendant le lot résolution (base `6497ebe0`), `editor-domains` échoue sur
`Remplacement atomique du fichier refuse`, après 147 autres passages. Le fichier
`permission-roundtrip.json.tmp` reste dans `domain-contracts`, sans attribut
lecture seule. Aucun éditeur n'était trouvé actif. Le code Win32 initial était
perdu : la cause précise n'est donc pas établie.

`writeJson` conserve maintenant les deux chemins et le code système dans
`filesystem_error`, sans changer la stratégie d'écriture atomique, ajouter des
retries ou supprimer le fichier destination. Le rejeu ciblé après cette
instrumentation passe **1/1** ; il ne prouve pas que le refus intermittent est
corrigé. Clang-tidy final passe ; un include direct manquant a été corrigé.

`evidence.zip` conserve le premier échec, le rejeu et les scans, avec SHA-256.
Le prochain refus exploitable doit être diagnostiqué avec son code système.
