# MiniShell - Implémentation d'un Shell Unix

## Aperçu du Projet

MiniShell est un shell Unix léger qui exécute des commandes avec contrôle de flux, redirections d'entrée/sortie et commandes intégrées.

## Auteurs

- **Habiba Benkemouche**
- **Loubna El hafi**

## Fonctionnalités

### 1. Exécution Simple
```bash
$ ls -la
$ echo "hello"
$ pwd
```

### 2. Exécution en Arrière-Plan
```bash
$ sleep 10 &
$ pwd
```

### 3. Opérateur d'Inversion (!)
```bash
$ ! false && echo "succès"
succès
$ ! true || echo "échec"
échec
```

### 4. Séquences Inconditionnelles
```bash
$ echo "a" ; echo "b" ; echo "c"
a
b
c

$ sleep 2 & echo "continue"
continue
```

### 5. Séquences Conditionnelles
```bash
$ true && echo "succès"
succès

$ false || echo "fallback"
fallback
```

### 6. Redirections d'Entrée/Sortie
```bash
$ cat < /etc/hostname
$ echo "test" > output.txt
$ ls -la >> listing.txt
$ ls /invalid 2> error.txt
```

### 7. Tubes (Pipes)
```bash
$ ls -la | grep "parser"
$ cat /etc/passwd | wc -l
$ echo "hello" | tr 'a-z' 'A-Z'
HELLO
```

### 8. Commandes Intégrées
```bash
$ cd /tmp
$ pwd
/tmp

$ export MY_VAR=hello
$ unset MY_VAR
```
## Compilation et Utilisation

```bash
make clean
make
./minishell
```

## Exemples d'Utilisation

### Commandes Simples
```bash
$ ls -la
$ echo "hello world"
$ pwd
```

### Exécution en Arrière-Plan
```bash
$ sleep 10 &
$ pwd
```

### Opérateur d'Inversion
```bash
$ ! false && echo "succès"
succès
```

### Séquences
```bash
$ echo "a" ; echo "b" ; echo "c"
a
b
c
```

### Conditionnelles
```bash
$ true && echo "oui"
oui

$ false || echo "fallback"
fallback
```

### Redirections
```bash
$ cat < /etc/hostname
$ echo "test" > output.txt
$ ls /invalid 2> error.txt
```

### Tubes
```bash
$ ls -la | grep "parser"
$ cat /etc/passwd | wc -l
```

### Commandes Intégrées
```bash
$ cd /tmp
$ pwd /tmp

$ export MY_VAR=hello
$ unset MY_VAR
$ exit
```

### Gestion des processus en arrière-plan (SIGCHLD)
```
Un gestionnaire du signal SIGCHLD est installé au démarrage du shell afin d’éviter l’apparition de processus zombies lors de l’exécution de commandes en arrière-plan.

Lorsqu’un processus fils se termine, le shell appelle waitpid() en mode non bloquant pour libérer correctement les ressources associées.

Cette gestion garantit :

 l’absence de processus zombies,

 un shell stable lors d’exécutions répétées en arrière-plan,

 un comportement conforme à celui d’un shell Unix élémentaire.
```

### Limitations

- Maximum 128 commandes par ligne
- Maximum 128 arguments par commande
- Maximum 4096 caractères par ligne
- Pas de support pour les guillemets ou l'échappement
- Pas de support pour l'historique des commandes

## Statut du Projet

✅ **Fonctionnalités Implémentées:**
- Exécution simple de commandes
- Exécution en arrière-plan (`&`)
- Opérateur d'inversion (`!`)
- Séquences inconditionnelles (`;`)
- Séquences conditionnelles (`&&`, `||`)
- Redirections d'entrée/sortie
- Tubes (pipes)
- Commandes intégrées (`cd`, `pwd`, `exit`, `export`, `unset`)
