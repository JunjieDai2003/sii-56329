// MundoCliente.cpp: implementation of the CMundo class (Cliente).
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoCliente.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>

#define RUTA_MEM "/tmp/mem_tenis"
#define RUTA_FIFO_COORDS "/tmp/fifo_coords"
#define RUTA_FIFO_TECLAS "/tmp/fifo_teclas"

CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{
	if (fd_coords >= 0) close(fd_coords);
	if (fd_teclas >= 0) close(fd_teclas);

	if (datos != NULL && datos != MAP_FAILED)
		munmap(datos, sizeof(DatosMemCompartida));
}

void CMundo::InitGL()
{
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);

	glMatrixMode(GL_PROJECTION);
	gluPerspective(40.0, 800 / 600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable(GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r, g, b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT) - 18 - y, 0);
	int len = strlen(mensaje);
	for (int i = 0; i < len; i++)
		glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, mensaje[i]);

	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable(GL_DEPTH_TEST);
}

void CMundo::OnDraw()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	gluLookAt(0.0, 0, 17,
		0.0, 0.0, 0.0,
		0.0, 1.0, 0.0);

	char cad[100];
	sprintf(cad, "Jugador1: %d", puntos1);
	print(cad, 10, 0, 1, 1, 1);
	sprintf(cad, "Jugador2: %d", puntos2);
	print(cad, 650, 0, 1, 1, 1);

	for (size_t i = 0; i < paredes.size(); i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	glutSwapBuffers();
}

void CMundo::OnTimer(int value)
{
	if (fd_coords >= 0)
	{
		char cad[200];
		int n = read(fd_coords, cad, sizeof(cad));
		if (n > 0)
		{
			sscanf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
				&esfera.centro.x, &esfera.centro.y,
				&jugador1.x1, &jugador1.y1, &jugador1.x2, &jugador1.y2,
				&jugador2.x1, &jugador2.y1, &jugador2.x2, &jugador2.y2,
				&puntos1, &puntos2);
		}
		if (n <= 0 || puntos1 >= 3 || puntos2 >= 3)
		{
			printf("Fin de la partida en cliente. Marcador: Jugador 1 (%d) - Jugador 2 (%d)\n", puntos1, puntos2);
			close(fd_coords);
			fd_coords = -1;
			if (fd_teclas >= 0) { close(fd_teclas); fd_teclas = -1; }
			exit(0);
		}
	}

	if (datos != NULL && datos != MAP_FAILED)
	{
		datos->esfera = esfera;
		datos->raqueta1 = jugador1;
		if (datos->accion == 1)
			OnKeyboardDown('w', 0, 0);
		else if (datos->accion == -1)
			OnKeyboardDown('s', 0, 0);
	}
}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	if (fd_teclas >= 0)
	{
		char cad[100];
		memset(cad, 0, sizeof(cad));
		sprintf(cad, "%c", key);
		write(fd_teclas, cad, sizeof(cad));
	}
}

void CMundo::Init()
{
	Plano p;
	// Pared inferior
	p.x1 = -7; p.y1 = -5;
	p.x2 = 7;  p.y2 = -5;
	paredes.push_back(p);

	// Pared superior
	p.x1 = -7; p.y1 = 5;
	p.x2 = 7;  p.y2 = 5;
	paredes.push_back(p);

	fondo_izq.r = 0;
	fondo_izq.x1 = -7; fondo_izq.y1 = -5;
	fondo_izq.x2 = -7; fondo_izq.y2 = 5;

	fondo_dcho.r = 0;
	fondo_dcho.x1 = 7; fondo_dcho.y1 = -5;
	fondo_dcho.x2 = 7; fondo_dcho.y2 = 5;

	jugador1.g = 0;
	jugador1.x1 = -6; jugador1.y1 = -1;
	jugador1.x2 = -6; jugador1.y2 = 1;

	jugador2.g = 0;
	jugador2.x1 = 6; jugador2.y1 = -1;
	jugador2.x2 = 6; jugador2.y2 = 1;

	puntos1 = 0;
	puntos2 = 0;

	// Memoria compartida con el bot
	int fd_mem = open(RUTA_MEM, O_RDWR | O_CREAT | O_TRUNC, 0666);
	if (fd_mem == -1)
	{
		perror("Error al crear el archivo de memoria compartida");
		datos = NULL;
	}
	else
	{
		ftruncate(fd_mem, sizeof(DatosMemCompartida));
		datos = (DatosMemCompartida*)mmap(NULL, sizeof(DatosMemCompartida), PROT_READ | PROT_WRITE, MAP_SHARED, fd_mem, 0);
		if (datos == MAP_FAILED)
		{
			perror("Error en mmap de MundoCliente");
			datos = NULL;
		}
		else
		{
			datos->accion = 0;
		}
		close(fd_mem);
	}

	// Conexion por FIFOs con el servidor
	mkfifo(RUTA_FIFO_TECLAS, 0666);
	fd_coords = open(RUTA_FIFO_COORDS, O_RDONLY);
	if (fd_coords < 0)
		perror("Error al abrir fifo_coords en cliente (ejecuta servidor primero)");

	fd_teclas = open(RUTA_FIFO_TECLAS, O_WRONLY);
	if (fd_teclas < 0)
		perror("Error al abrir fifo_teclas en cliente");
}
