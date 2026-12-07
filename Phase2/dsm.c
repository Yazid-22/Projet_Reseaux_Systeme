#include "dsm_impl.h"

static void erreur(const char *msg)
{
  perror(msg);
  exit(EXIT_FAILURE);
}
/* Ces deux variables sont utilisables  */
/* dans les programmes utilisateurs     */
int dsm_node_num;
int dsm_node_id;

dsm_page_info_t table_page[PAGE_NUMBER];

static dsm_proc_t *procs = NULL;
static pthread_t   comm_daemon;

static void *dsm_comm_daemon(void *arg)
{  
   while(1){
     /* a modifier */
     printf("[PROC %i] Waiting for incoming reqs \n", dsm_node_id);
     sleep(2);
   }
   return NULL;
}

/* traitant de signal adequat */
static void segv_handler(int sig, siginfo_t *info, void *context)
{
  (void)sig;
  (void)context;

  void *addr = info->si_addr; /* adresse qui a provoque une erreur */

  if ((addr >= (void *)BASE_ADDR) && (addr < (void *)TOP_ADDR)) {
    int numpage = address2num((char *)addr);
    int owner = get_owner(numpage);

    if (owner < 0 || owner >= dsm_node_num || procs[owner].fd < 0) {
      abort();
    }

    dsm_req_t req;
    memset(&req, 0, sizeof(req));
    req.type     = DSM_REQ;
    req.source   = dsm_node_id;
    req.page_num = numpage;

    if (write_exact(procs[owner].fd, &req, sizeof(req)) != 0) {
      erreur("write_exact(DSM_REQ)");
    }

    /* TODO Etape 3 : attendre la reception de la page via le thread de comm */
  } else {
    /* SIGSEGV normal : ne rien faire */
    abort();
  }
}

/* Seules ces trois dernieres fonctions sont visibles et utilisables */
/* dans les programmes utilisateurs de la DSM                        */
char *dsm_init(void)
{   
  /* Recuperation de la valeur des variables d'environnement */
  /* DSMEXEC_RANKNUM et DSMEXEC_RANKID */
  /* et affectation des variables dsm_node_num et dsm_node_id */
  
  /* Recuperation de l'adresse IP ou du nom de machine */
  /* et du numero de port . Ces informations sont aussi passees */ 
  /* sous forme de variables d'environnement */
  char *env_rank = getenv("DSMEXEC_RANKID");
  char *env_nb = getenv("DSMEXEC_RANKNUM");
  char *env_host = getenv("DSMEXEC_HOSTNAME");
  char *env_port = getenv("DSMEXEC_PORTNUM");

  if (env_rank == NULL || env_nb == NULL || env_host == NULL || env_port == NULL) {
    erreur("Variables d'environnement DSMEXEC manquantes");
  }

  dsm_node_id = atoi(env_rank);
  dsm_node_num = atoi(env_nb);
  if (dsm_node_id < 0 || dsm_node_num <= 0 || dsm_node_id >= dsm_node_num) {
  erreur("Valeurs de rang invalides");
  }

  int port_local = 0;
  int sock_ecoute = socket_creation(&port_local, 0);
  if (sock_ecoute < 0) {
  erreur("socket_creation");
  }

  proc_conn_info_t infos_moi;
  memset(&infos_moi, 0, sizeof(infos_moi));
  infos_moi.rank = dsm_node_id;
  infos_moi.port_num = port_local;
  if (gethostname(infos_moi.machine, MAX_STR) < 0)
  {
    erreur("gethostname");
  }

  int sock_exec = connect_to_host(env_host, atoi(env_port));
  if (sock_exec < 0)
  {
    erreur("connect_to_host(dsmexec)");
  }

  size_t taille_info = sizeof(proc_conn_info_t);
  if (write_exact(sock_exec, &dsm_node_id, sizeof(int)) != 0)
    erreur("write_exact(rank)");
  if (write_exact(sock_exec, &taille_info, sizeof(size_t)) != 0)
    erreur("write_exact(taille_info)");
  if (write_exact(sock_exec, &infos_moi, taille_info) != 0)
    erreur("write_exact(infos_moi)");

  procs = calloc((size_t)dsm_node_num, sizeof(dsm_proc_t));
  if (procs == NULL)
    erreur("calloc(procs)");

  for (int i = 0; i < dsm_node_num; i++) {
    procs[i].fd = -1;
    if (read_exact(sock_exec, &procs[i].connect_info, taille_info) != 0)
      erreur("read_exact(connect_info)");
  }
  close(sock_exec);

  for (int j = dsm_node_id + 1; j < dsm_node_num; j++) {
    int fd_pair = connect_to_host(procs[j].connect_info.machine,procs[j].connect_info.port_num);
    if (fd_pair < 0)
      erreur("connect_to_host(pair)");
    if (write_exact(fd_pair, &dsm_node_id, sizeof(int)) != 0)
      erreur("write_exact(id pair)");
    procs[j].fd = fd_pair;
  }

  for (int k = 0; k < dsm_node_id; k++) {
    int fd_accept;
    do {
      fd_accept = accept(sock_ecoute, NULL, NULL);
    } while (fd_accept < 0 && errno == EINTR);
    if (fd_accept < 0)
      erreur("accept");

    int rang_distant = -1;
    if (read_exact(fd_accept, &rang_distant, sizeof(int)) != 0)
      erreur("read_exact(rang_distant)");
    if (rang_distant < 0 || rang_distant >= dsm_node_num) {
      fprintf(stderr, "Rang distant invalide: %d\n", rang_distant);
      exit(EXIT_FAILURE);
    }
    procs[rang_distant].fd = fd_accept;
  }

  close(sock_ecoute);


  /* Connexion au processus dsmexec en utilisant ces deux infos */
  
  /* Creation de la socket d'ecoute pour etablir les connexions */
  /* avec les autres processus applicatifs utilisant la dsm */
  
  /* Envoi des infos de connexion au processus dsmexec */
  /* (structure de type proc_conn_info_t) */
  /* Cette structure est opaque pour dsmexec */
  /* donc il faut : 1- envoyer le rang du processus */
  /*                2- envoyer la taille */
  /*                3- envoyer la structure proprement dite */  
  
  /* On ecoute sur la socket d'ecoute */

  /* Allocation du tableau procs */
  
    
  /* Recuperation des infos de connexion des autres processus */
  /* Ces informations sont envoyees par dsmexec */
  /* ce sont des structures de type proc_conn_info_t */
  
  /* initialisation des connexions */ 
  /* avec les autres processus : sequence connect/accept */
  
  /* Allocation des pages en tourniquet */
  for(int idx = 0; idx < PAGE_NUMBER; idx ++){
    dsm_map_page(idx);
    if ((idx % dsm_node_num) == dsm_node_id){
      dsm_protect_page(idx, PROT_READ | PROT_WRITE);
      dsm_reset_page(idx);
    }
    else {
      dsm_protect_page(idx, PROT_NONE);
    }
    dsm_change_info(idx, idx % dsm_node_num);
  }
  
  /* mise en place du traitant de SIGSEGV */
  struct sigaction act;
  act.sa_flags     = SA_SIGINFO; 
  act.sa_sigaction = segv_handler;
  sigaction(SIGSEGV, &act, NULL);
  
  /* creation du thread de communication           */
  /* ce thread va attendre et traiter les requetes */
  /* des autres processus                          */
  pthread_create(&comm_daemon, NULL, dsm_comm_daemon, NULL);

  fflush(NULL);
  
  /* Adresse de début de la zone de mémoire partagée */
  return ((char *)BASE_ADDR);
}

void dsm_finalize(void)
{
  fflush(NULL);
  
   /* fermer proprement les connexions avec les autres processus */

   /* terminer *correctement* le thread de communication */
   /* pour le moment :  */
  pthread_cancel(comm_daemon);
  
  pthread_join(comm_daemon, NULL);
  
  return;
}

int dsm_page_size(void)
{
  return PAGE_SIZE;
}

