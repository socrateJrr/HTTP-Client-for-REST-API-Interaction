# Tema 3 - Protocoale de comunicatie
## Descrierea temei
- aceasta aplicatie implementeaza un client HTTP in C care comunica cu un server
- clientul suporta autentificare, adaugare de utilizatori si administrarea de
 filme si colectii
## requests.c
- sunt ca cele din laborator urmarand indicatiile de acolo cu ceea ce sa contina
 (todo urile din laborator) + functiile de acolo pentru server adaptate ca sa nu
  depinda de buffer.c incercand sa urmaresc structura recomandata in cerinta temei
### compute_message
- concateneaza linia la mesaj, urmata de \r\n
### open_connection
- creeaza un socket TCP
- configureaza structura de adresa
- incearca conectarea
### send_to_server
- foloseste send() pentru a trimite mesajul
### receive_from_server
- Citeste date in buffer
- Detecteaz sfarsitul headerelor
- Verifica Content-Length pentru body
- Realoca bufferul daca e necesar
### compute_get_request
- genereaza o cerere http get
### compute_post_request
- genereaza o cerere http post
### compute_delete_request
- genereaza o cerere http delete
### compute_put_request
- genereaza o cerere http put

## client.c
- avem niste variabile globale pentru cookie ul de sesiune, pentru userul conectat si pentru token
- pentru fiecare comanda scrisa de utilizator, se apeleaza o functie cu numele respectiv
- in fiecare functie se cer informatiile necesrae pentru indeplinirea comenzii(ex. username, password, id...)
- se obtine obiectul json si se adauga fiecare camp primit de la utilizator, daca e
 necesar(ex. pentru delete_user nu e nevoie)
- se converteste obiectul json intr un string
- apoi se deschide conexiunea cu serverul, se creeaza cererea post/get/put/delete
 si se trimit datele serverului
- se primeste raspunsul de la server si analizam sa vedem daca e eroare, daca a fost
 succes sau realizarea celorlalte cerinte cerute de fiecare functie
- in plus se extrage cookie ul(login uri), token ul in functie de comanda

### Exemplu de ce face fiecare functie
### handle_login_admin()
- autentificare admin
- cere username si parola
- trimite cerere POST la /api/v1/tema/admin/login
- extrage cookie din răspuns
### handle_add_user()
- adauga utilizator nou
- cere username si parola
- trimite POST la /api/v1/tema/admin/users

### extract_hVal
- extrage token ul si cookie ul din header

## utils.c
- cateva functii care ajuta la validarea unui numar sau pentru parsare

## Parson.c/Parson.h
- am folosit biblioteca Parson pentru manipularea json
- este usor de integrat, am dat doat git clone in proiect si am copiat
 fisierele necesare in radacina
- numele functiilor sunt descriptive(a fost usor studiul lor) astfel mi a fost usor
 sa ma focusez pe logica, nu parsare (cu o functie se extragea direct valoarea unei chei)
- serilizarea usoara si rapida pentru cererile https

