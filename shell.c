//Chris Pinola shell.c for Project D
main(){

	int i;
	char line[80];		//command line typed by user
	char filename[7];	//name after type, exec, and copy commands
	char buffer[13312];	//file contents
	int sectorsRead;
	char dir[512];		//directory sector for dir
	char name[7];
	char num[4];		//sectory count as text for dir
	int entry;
	int j;
	int sectors;
	int tens;
	char delname[7];	//name for del
	char copyname[7];	//dest name for copy
	int k;
	char createname[7];	//name for create
	int pos;
	int done;

	while(1){
		//shows shell prompt
		syscall(0, "SHELL> ", 0, 0);
		syscall(1, line, 0, 0);

		//pull the first argument out of the line, stops at 6 characters or end of word
		i = 0;
		while(i < 6 && line[5+i] != 0 && line[5+i] != 0xa && line[5+i] != 0xd && line[5+i] != ' '){
			filename[i] = line[5+i];
			i++;
		}
		filename[i] = '\0';

		//reads the file and prints whatever it contains
		if(line[0]=='t' && line[1]=='y' && line[2]=='p' && line[3]=='e' && line[4]==' '){
			syscall(3, filename, buffer, &sectorsRead);
			if(sectorsRead > 0){
				syscall(0, buffer, 0, 0);
			}
			else{
				syscall(0, "File not found\r\n", 0, 0);
			}
		}

		//checks whether prog exists, then has kernel load and run it
		else if(line[0]=='e' && line[1]=='x' && line[2]=='e' && line[3]=='c' && line[4]==' '){

			syscall(3, filename, buffer, &sectorsRead);
			if(sectorsRead > 0){
				syscall(4, filename, 0, 0);
			}
			else{
				syscall(0, "Program doesnt exist\r\n", 0, 0);
			}
		}

		//reads dir sector and prints name + size of every file whose entry does not start with \0
		else if(line[0]=='d' && line[1]=='i' && line[2]=='r' && (line[3]==0xa || line[3]==0xd || line[3]==' ' || line[3]==0)){
			syscall(2, dir, 2, 0); //read directory sector

			for(entry = 0; entry < 512; entry = entry + 32){
				if(dir[entry] == 0) //deleted or empty
					continue;

				//copy the name (max 6 chars) and terminate it
				for(j = 0; j < 6; j++){
					if(dir[entry + j] == 0)
						break;
					name[j] = dir[entry + j];
				}
				name[j] = '\0';

				//count sectors
				sectors = 0;
				for(j = 6; j < 32; j++){
					if(dir[entry + j] == 0)
						break;
					sectors++;
				}

				//convert sectors to text
				tens = 0;
				while(sectors >= 10){
					sectors = sectors - 10;
					tens++;
				}
				j = 0;
				if(tens > 0)
					num[j++] = '0' + tens;
				num[j++] = '0' + sectors;
				num[j] = '\0';

				syscall(0, name, 0, 0);
				syscall(0, "  ", 0, 0);
				syscall(0, num, 0, 0);
				syscall(0, " sectors\r\n", 0, 0);
			}
		}

		//parses the name after del and asks kernel to delete file
		else if(line[0]=='d' && line[1]=='e' && line[2]=='l' && line[3]==' '){
			i = 0;
			while(i < 6 && line[4+i] != 0 && line[4+i] != 0xa &&
			      line[4+i] != 0xd && line[4+i] != ' '){
				delname[i] = line[4+i];
				i++;
			}
			delname[i] = '\0';

			syscall(7, delname, 0, 0);
		}

		//reads the first file into the buffer and writes it as the second file with the same number of sectors
		//copies whole sectors
		else if(line[0]=='c' && line[1]=='o' && line[2]=='p' && line[3]=='y' && line[4]==' '){

			//skip past the first name (even if longer than 6 chars)
			j = 5;
			while(line[j] != ' ' && line[j] != 0 && line[j] != 0xa && line[j] != 0xd)
				j++;

			//skip spaces between the names
			while(line[j] == ' ')
				j++;

			//copy up to 6 chars of the second name
			k = 0;
			while(k < 6 && line[j] != 0 && line[j] != 0xa &&
			      line[j] != 0xd && line[j] != ' '){
				copyname[k] = line[j];
				k++;
				j++;
			}
			copyname[k] = '\0';

			if(filename[0] == '\0' || copyname[0] == '\0'){
				syscall(0, "Usage: copy file1 file2\r\n", 0, 0);
			}
			else{
				syscall(3, filename, buffer, &sectorsRead);     //read file1
				if(sectorsRead > 0){
					syscall(8, buffer, copyname, sectorsRead);  //write file2
				}
				else{
					syscall(0, "File not found\r\n", 0, 0);
				}
			}
		}
		else if(line[0]=='c' && line[1]=='r' && line[2]=='e' && line[3]=='a' &&
		        line[4]=='t' && line[5]=='e' && line[6]==' '){

			//parse the file name
			k = 0;
			while(k < 6 && line[7+k] != 0 && line[7+k] != 0xa &&
			      line[7+k] != 0xd && line[7+k] != ' '){
				createname[k] = line[7+k];
				k++;
			}
			createname[k] = '\0';

			if(createname[0] == '\0'){
				syscall(0, "Usage: create filename\r\n", 0, 0);
			}
			else{
				pos = 0;
				done = 0;
				while(!done){
					syscall(0, "> ", 0, 0);
					syscall(1, line, 0, 0);

					//empty line = just the newline readString adds
					if(line[0] == 0xa || line[0] == 0xd || line[0] == 0){
						done = 1;
					}
					else{
						j = 0;
						while(line[j] != 0 && pos < 13309){
							if(line[j] == 0xa){
								buffer[pos++] = 0xd;   //\r so type lines up
								buffer[pos++] = 0xa;
							}
							else{
								buffer[pos++] = line[j];
							}
							j++;
						}
						if(pos >= 13309)
							done = 1;              //buffer full
					}
				}
				buffer[pos++] = '\0';

				//sectors needed = ceil(pos / 512), no division
				k = 0;
				j = pos;
				while(j > 0){
					k++;
					j = j - 512;
				}

				syscall(8, buffer, createname, k);
			}
		}
		else{
			syscall(0, "Invalid Command\r\n", 0, 0);
		}
	}
}
