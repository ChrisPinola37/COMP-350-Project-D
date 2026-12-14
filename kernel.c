//Chris Pinola kernel.c for Project D


void printString(char*);
void printChar(char);
void readString(char*);
void readSector(char*, int);
void handleInterrupt21(int, int, int, int);
void readFile(char*, char*, int*);
void executeProgram(char*, name);
void terminate();
void writeSector(char*, int);
void deleteFile(char*);
void writeFile(char*, char*, int);

void main(){
//	printString("Hello World");
//	char line[80];
//	printString("Enter a line: ");
//	readString(line);
//	printString(line);
//	char buffer[512];
//	readSector(buffer, 30);
//	printString(buffer);
//	makeInterrupt21();
//	interrupt(0x21, 0, 0, 0, 0);
//	interrupt(0x21, 1, line, 0, 0);
//	interrupt(0x21, 0, line, 0, 0);


//	char buffer[13312];   /*this is the maximum size of a file*/
//	int sectorsRead;
//	makeInterrupt21();
//	interrupt(0x21, 3, "messag", buffer, &sectorsRead);   /*read the file into buffer*/
//	if (sectorsRead>0)
//		interrupt(0x21, 0, buffer, 0, 0);   /*print out the file*/
//	else
//		interrupt(0x21, 0, "messag not found\r\n", 0, 0);  /*no sectors read? then print an error*/
//	while(1);   /*hang up*/

	makeInterrupt21();
//	interrupt(0x21, 8, "this is a test message", "testmg", 3);
	interrupt(0x21, 4, "shell", 0, 0);
	while(1);
}

//prints null terminated string to the screen one character at a time
void printString(char* string){
	int i = 0;

        while(string[i] != 0x0){
        	printChar(string[i]);
		i++;
        }

}

//prints a single character to screen using bios interrupt
void printChar(char i){
	i = interrupt(0x10, 0xe*256+i, 0, 0, 0);
}

void readString(char* line){
//reads line from keyboard, allows for backspacing 
	int count;
	int i = 0;
	int enter = 0xd;
	int back = 0x8;

	while(1){
		count = interrupt(0x16, 0, 0, 0, 0);
		//enter moves cursor to the next line
		if(count == enter){
			printChar(enter);
			printChar(0xa);
			break;
		}
		//backspace removes a character after each backstroke
		if(count == back){
			line[i--];
			printChar(back);
			printChar(' ');
			printChar(back);
		}
		//normal keystroke is stored and echoed
		else{
			line[i++] = count;
			printChar(count);
		}
	}

	line[i++] = 0xa;
	line[i++] = 0x0;
}
//reads 512 byte sector from disk into buffer using bios interrupt
void readSector(char* buffer, int sector){

	int ax = 2*256 + 1;	//ah = 2, al = 1 sector
	int bx = buffer;	//destination address
	int cx = 0*256 + (sector + 1);	//ch = 0, cl = sector
	int dx = 0*256 + 0x80;	// dh = 0, dl = 0x80
	interrupt(0x13, ax, bx, cx, dx);
}

//writes 512 bytes from buffer to one disk sector using bios interrupt
void writeSector(char* buffer, int sector){

	int ax = 3*256 + 1;	//ah = 3
	int bx = buffer;	//source address
	int cx = 0*256 + (sector + 1);
	int dx = 0*256 + 0x80;
	interrupt(0x13, ax, bx, cx, dx);

}

//looks up filename in directory
//reads every sector of the file into buffer, sets sectorsRead to number of sectors read
//if no file found, sectorsRead is 0
void readFile(char* filename, char* buffer, int* sectorsRead){
	char dir[512];
    	int fileEntry;
    	int i;
	int match;
    	int sector;

    	*sectorsRead = 0;

    	readSector(dir, 2);
	//check each 32 byte directory entry
    	for (fileEntry = 0; fileEntry < 512; fileEntry = fileEntry + 32){
        	if (dir[fileEntry] == 0)//empty entry
            		continue;
		//compare up to 6 characters of the name
        	match = 1;
        	for (i = 0; i < 6; i++){
            		if (filename[i] != dir[fileEntry + i]){
                		match = 0;
                		break;
            		}
            		if (filename[i] == 0)
                		break;
        	}
		//if found, load each listed sector until 0 is reached
        	if (match == 1){
          		for (i = 6; i < 32; i++){
                		sector = dir[fileEntry + i] & 0xFF;
                		if (sector == 0)
                    			break;
                		readSector(buffer, sector);
                		buffer = buffer + 512;
                		*sectorsRead = *sectorsRead + 1;
            		}
            		return;
        	}
    	}

}

//loads the program called name from disk into memory segment 0x2000 and starts running it
void executeProgram(char* name){
	char buffer[13312];
	int sectorsRead;
	int i;

	readFile(name, buffer, &sectorsRead);

	if(sectorsRead == 0){
		printString("Program doesnt exist\r\n");
		return;
	}

	for(i = 0; i < sectorsRead * 512; i++){
		putInMemory(0x2000, i, buffer[i]);
	}
	launchProgram(0x2000);
}

//called when a user program finishes
//reloads and runs the shell, the name is built on the stack so its in the kernels own memory
void terminate(){
	char shellname[6];

	shellname[0] = 's';
	shellname[1] = 'h';
	shellname[2] = 'e';
	shellname[3] = 'l';
	shellname[4] = 'l';
	shellname[5] = '\0';
	executeProgram(shellname);
}

//deletes filename by marking its directory as deleted
void deleteFile(char* filename){
	char dir[512];
	char map[512];
	int fileEntry;
	int i;
	int match;
	int sector;

	readSector(map, 1);
	readSector(dir, 2);

	for(fileEntry = 0; fileEntry < 512; fileEntry = fileEntry + 32){
		if(dir[fileEntry] == 0)
			continue;

		//same name comparison as readFile
		match = 1;
		for(i = 0; i < 6; i++){
			if(filename[i] != dir[fileEntry + i]){
				match = 0;
				break;
			}
			if(filename[i] == 0)
				break;
		}

		if(match == 1){
			//mark the directory entry as deleted
			dir[fileEntry] = '\0';

			//free each sector in the map
			for(i = 6; i < 32; i++){
				sector = dir[fileEntry + i] & 0xFF;
				if(sector == 0)
					break;
				map[sector] = 0;
			}

			//write both back to disk
			writeSector(map, 1);
			writeSector(dir, 2);
			return;
		}
	}

	printString("File not found\r\n");
}

//creates a new file containing numberOfSectors from buffer
//finds free directory entry, stores name, then for each sector finds free spot in the map
void writeFile(char* buffer, char* filename, int numberOfSectors){
	char map[512];
	char dir[512];
	int entry;
	int i;
	int s;
	int sector;

	//a directory entry only has room for 26 sector numbers
	if(numberOfSectors > 26)
		return;

	//load map and directory
	readSector(map, 1);
	readSector(dir, 2);

	//find a free directory entry
	for(entry = 0; entry < 512; entry = entry + 32){
		if(dir[entry] == '\0')
			break;
	}
	if(entry == 512)
		return;

	//copy the name, padding with '\0'
	for(i = 0; i < 6; i++){
		if(filename[i] == '\0')
			break;
		dir[entry + i] = filename[i];
	}
	for(; i < 6; i++)
		dir[entry + i] = '\0';

	//one free sector per file sector
	sector = 3;
	for(s = 0; s < numberOfSectors; s++){
		//find a free sector, starting at 3
		while(sector < 256 && map[sector] != 0)
			sector++;
		if(sector == 256)
			return;

		map[sector] = 0xFF;
		dir[entry + 6 + s] = sector;
		writeSector(buffer + s * 512, sector);
	}

	//zero the rest of the sector list
	for(i = entry + 6 + numberOfSectors; i < entry + 32; i++)
		dir[i] = 0;

	//write map and directory back
	writeSector(map, 1);
	writeSector(dir, 2);
}

void handleInterrupt21(int ax, int bx, int cx, int dx){
//	printString("Hello World (Step 4 test)");

	if(ax == 0){
		printString(bx);
	}
	else if(ax == 1){
		readString(bx);
	}
	else if(ax == 2){
		readSector(bx, cx);
	}
	else if(ax == 3){
		readFile(bx, cx, dx);
	}
	else if(ax == 4){
		executeProgram(bx);
	}
	else if(ax == 5){
		terminate();
	}
	else if(ax == 6){
		writeSector(bx, cx);
	}
	else if(ax == 7){
		deleteFile(bx);
	}
	else if(ax == 8){
		writeFile(bx, cx, dx);
	}
	else{
		printString("error");
	}
}
