#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>

void	putstr_fd(char *msg, int fd)
{
	if (!msg)
		return ;
	write (fd, msg, strlen(msg));
}

void	error(char *msg)
{
	if (!msg)
		putstr_fd("Fatal error\n", 2);
	else
		putstr_fd(msg, 2);
	exit (1);
}

int	main(int argc, char **argv)
{
	if (argc != 2)
		error("Wrong number of arguments\n");
	
	int	sockfd, connfd;
	socklen_t len;
	struct sockaddr_in servaddr, cli;

	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd == -1)
		error(NULL);
	bzero(&servaddr, sizeof(servaddr));

	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = htonl(2130706433);
	servaddr.sin_port = htonl(atoi(argv[1]));

	if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)))
		error(NULL);

	if (listen(sockfd, 10))
		error(NULL);

	len = sizeof(cli);

	connfd = accept(sockfd, (struct sockaddr *)&cli, &len);
	if (connfd < 0)
		error(NULL);
	putstr_fd("Connection accepted\n", 1);
}