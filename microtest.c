#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>


typedef struct s_client
{
	int id;
	char buff[4096];
} t_client;

t_client clients[1024];

int max_fd = 0;
int curr_id = 0;

fd_set current;
fd_set read_set;
fd_set write_set;

char	write_buff[4096];
char	read_buff[4096];

void	putstr_fd(char *msg, int fd)
{
	if (!msg)
		return ;
	write (fd, msg, strlen(msg));
}

void	msg(char *msg)
{
	putstr_fd(msg, 1);
}

void	error(char *msg)
{
	if (!msg)
		putstr_fd("Fatal error\n", 2);
	else
		putstr_fd(msg, 2);
	exit (1);
}

void	send_to_cli(int fd)
{
	for (int i = 0; i <= max_fd; i++)
	{
		if (FD_ISSET(i , &write_set) && i != fd)
		{
			if (send(i, write_buff, strlen(write_buff), 0) == -1)
				error(NULL);
		}
	}
}

int	main(int argc, char **argv)
{
	if (argc != 2)
		error("Wrong number of arguments\n");
	
	int	sockfd, cli_fd;
	struct sockaddr_in servaddr;

	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd == -1)
		error(NULL);

	FD_ZERO(&current);
	FD_SET(sockfd, &current);

	max_fd = sockfd;

	bzero(&servaddr, sizeof(servaddr));

	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = htonl(2130706433);
	servaddr.sin_port = htons(atoi(argv[1]));

	if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)))
		error(NULL);

	if (listen(sockfd, 10))
		error(NULL);

	while (1)
	{
		write_set = read_set = current;

		if (select(max_fd + 1, &read_set, &write_set, NULL, NULL) == -1)
			error(NULL);
		
		for (int fd = 0; fd <= max_fd; fd++)
		{
			if (FD_ISSET(fd, &read_set))
			{
				if (fd == sockfd)
				{
					struct sockaddr cli;
					socklen_t len = sizeof(cli);
					bzero(&cli, sizeof(cli));
					cli_fd = accept(sockfd, &cli, &len);
					if (cli_fd == -1)
						error(NULL);
					if (cli_fd > max_fd)
						max_fd = cli_fd;
					
					FD_SET(cli_fd, &current);

					clients[cli_fd].id = curr_id++;
					bzero(&clients[cli_fd].buff, sizeof(clients[cli_fd].buff));

					sprintf(write_buff, "Client %d just arrived\n", clients[cli_fd].id);
					send_to_cli(cli_fd);
				}

				else
				{
					int ret = recv(fd, read_buff, 4096 - 1, 0);
					if (ret <= 0)
					{
						sprintf(write_buff, "Client %d just disconnected\n", clients[fd].id);
						send_to_cli(fd);
						close(fd);
						FD_CLR(fd, &current);
						clients[fd].id = -1;
					}
					else
					{
						read_buff[ret] = 0;
						int msg_len = strlen(clients[fd].buff);

						for (int i = 0; i <= ret; i++)
						{
							if (read_buff[i] != '\n')
							{
								if (msg_len < 4096 - 1)
								{
									clients[fd].buff[msg_len] = read_buff[i];
									msg_len++;
								}
							}
							else
							{
								clients[fd].buff[msg_len] = 0;
								sprintf(write_buff, "Client %d : %s\n", clients[fd].id, clients[fd].buff);
								send_to_cli(fd);
								bzero(&clients[fd].buff, sizeof(clients[fd].buff));
								msg_len = 0;
							}
						}
					}
				}
			}	
		}
	}
}