#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include "connectionhandler.h"
#include "broadcastagent.h"
#include "util.h"

int main(int argc, char **argv)
{
	//"Remember: debugPrint CAN'T BE USED IN THREADS!!!"
	utilInit(argv[0]);
	const char *serverName = "Bananenserver"; 
	infoPrint("Chat server, group 09: %s",serverName);
	
	int c;
	int port = 8111;
	
	//evaluate command line arguments
	while ((c = getopt (argc, argv, "p:dh")) != -1){
		switch(c)
		{
		case 'p':
		{
			char *temp = optarg;
			//check for Letters
			for(size_t i = 0; i < strlen(temp); i++){
				if(temp[i] < 48 || temp[i] > 57){
					errorPrint("Character found in port that isn't a digit!");
					return EXIT_FAILURE;
				}	
			}
			port = strtol(optarg, NULL, 10);
			//check if in defined range.
			if(port < 1024 || port > 49151){
				errorPrint("Port not in defined range (1024-49151)!");
				return EXIT_FAILURE;	
			}			
			break;
		}
		case 'd':
		{
			debugEnable();
			infoPrint("Enabled Debug Mode");
			break;
		}
		case 'h':
		{
			infoPrint("Server Help:");
		    	infoPrint("Options:");
		    	infoPrint("-p [PORT]: Set alternative port (1024-49151)");
		    	infoPrint("-d: Enables debug mode.");
		    	infoPrint("-h: Shows the help menu.");
		    	return EXIT_SUCCESS;
	    	}
	    	case '?':
	    	{
    			errorPrint("One or more arguments are wrong!");
			return EXIT_FAILURE;
	    	}
	    	default:
	    	{
	    		errorPrint("Option not implemented.");
	    		return EXIT_FAILURE;
	    	}
		}
	}


	const int bcAgent = broadcastAgentInit();
	if (bcAgent < 0)
	{
		errorPrint("BroadcastAgent not created!");
	}
	int cHandler = connectionHandler((in_port_t)port);

	return cHandler != -1 ? EXIT_SUCCESS : EXIT_FAILURE;
}
