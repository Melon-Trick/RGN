# ARCH-001 — Lancement javac Windows

Le port de topologie ABI 1.51 en cours porte le SDK à 259 sources Java.
La liste de chemins absolus représente 32 763 caractères avant les options.
L’invocation directe dépasse la limite Windows et PowerShell refuse de lancer
`javac`, avec le message `StandardOutputEncoding is only supported when
standard output is redirected`. `javac -version` fonctionne dans la même session.

`run_tests.ps1` passe désormais tous les arguments via un fichier UTF-8
temporaire, cité et supprimé dans `finally`. Aucun fichier supplémentaire
n’est conservé dans les dossiers de classes. Les options `--release 25`,
`-Xlint:all` et `-Werror` sont inchangées.

La suite Java complète passe après correction, y compris avec le chemin
`build/Windows/coarse java`. Cette validation comprend le port de topologie
encore non committé au moment de ce correctif séparé. Le rapport du lot de
topologie conserve ses validations et layouts propres.

`evidence.zip` contient le résultat et le diagnostic, avec un manifeste SHA-256.
