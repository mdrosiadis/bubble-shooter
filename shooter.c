#include "raylib.h"
#include "raymath.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>


const size_t WIDTH = 800;
const size_t HEIGHT = 600;

typedef enum ball {
	BALL_EMPTY = 0,
	BALL_MAGENTA = 1,
	BALL_RED = 2,
	BALL_BLUE = 3,
	BALL_GREEN = 4,
	BALL_YELLOW = 5,
} Ball;

typedef enum side {
	LEFT = 0,
	RIGHT = 1,
} Side;


typedef struct row {
	Ball *balls;
} Row;

int randint(int a, int b) {
	return rand() % (b-a+1) + a;
}

#define MAX_GRID_SIZE 20

typedef struct grid {
	Row rows[MAX_GRID_SIZE];
	Vector2 offset;
	Side first_row_side;
	int n_rows;

} Grid;
Row grid[MAX_GRID_SIZE];

int N_COLS = 5;
const int GRID_SIZE = 55;
const int BALL_GAP = 1;
const int BALL_RADIUS = GRID_SIZE/2 - BALL_GAP;
const int BALLS_PER_ROW = 13;

const float SHOOTER_SPEED = 1000;

Color BALL_COLORS[] = {
	BLACK,
	MAGENTA,
	RED,
	BLUE,
	GREEN,
	YELLOW,
};

typedef struct {
	int x, y;
} GridCoord;

Side grid_side_at_y(Grid *grid, int y) {
	return ((int)grid->first_row_side + y) & 1;
}

int grid_xoff_at_y(Grid *grid, int y) {
	return grid_side_at_y(grid, y) * GRID_SIZE/2;
}

void render_grid(Grid *grid){
	for(int ri=0; ri < grid->n_rows; ri++) {
		const int yoff = ri * GRID_SIZE + grid->offset.y + GRID_SIZE/2;
		const int xoff = grid_xoff_at_y(grid, ri) + grid->offset.x;

		for(int i=0; i < BALLS_PER_ROW; i++) {
			int ballX = xoff + GRID_SIZE * i + (GRID_SIZE/2);
			int ballY = yoff;

			Ball ball = grid->rows[ri].balls[i];
			if(ball == BALL_EMPTY) continue;

			DrawCircle(ballX, ballY, BALL_RADIUS, BALL_COLORS[ball]);

		}

	}

}


Vector2 grid_cell_center(Grid *grid, int x, int y) {
	return (Vector2) {
		.x = x * GRID_SIZE + grid_xoff_at_y(grid, y) + grid->offset.x + GRID_SIZE/2,
		.y = y * GRID_SIZE + grid->offset.y + GRID_SIZE/2,
	};
}

GridCoord grid_position_to_coord(Grid *grid, Vector2 pos) {
	Vector2 proj_pos = Vector2Subtract(pos, grid->offset);

	int y = floorf(proj_pos.y / GRID_SIZE);
	int x = floorf((proj_pos.x - grid_xoff_at_y(grid, y)) / GRID_SIZE);

	return (GridCoord){.x = x, .y = y};
}


int grid_get_neighboors(Grid *grid, GridCoord coords, GridCoord *neighs) {
	int n = 0;
	int sd = grid_side_at_y(grid, coords.y);



	return 0;
}


enum {
	AIMING,
	TRAVELLING,
	BREAKING,
} game_state;

int main(void) {
	Grid grid = {
		.n_rows = 5,
		.offset = {.x = 30, .y = 0},
	};

	Ball * ball_store = malloc(BALLS_PER_ROW*MAX_GRID_SIZE*sizeof(Ball));
	for(int i=0; i < grid.n_rows; i++) {
		grid.rows[i].balls = ball_store + i * BALLS_PER_ROW;

		for(int bi=0; bi < BALLS_PER_ROW; bi++) 
			grid.rows[i].balls[bi] = randint(0, 5);

	}

	game_state = AIMING;

	Vector2 shooter_pos = {.x = WIDTH / 2, .y = HEIGHT - GRID_SIZE};
	Vector2 shooter_dir;
	Ball shooter_color = BALL_MAGENTA;

	InitWindow(WIDTH, HEIGHT, "Hello");
	SetTargetFPS(60);

	while(!WindowShouldClose()) {
		ClearBackground((Color){18, 18, 18, 0});

		BeginDrawing();
		render_grid(&grid);
		//DrawCircle(WIDTH/2, HEIGHT/2, 20, GREEN);
		//

		// printf("%f\n", GetFrameTime());

		switch (game_state) {
			case AIMING: {
				shooter_pos = (Vector2){.x = WIDTH / 2, .y = HEIGHT - GRID_SIZE};
				Vector2 mouse_pos = GetMousePosition();
				shooter_dir = 
					Vector2Normalize(
						Vector2Subtract(mouse_pos, shooter_pos)
					);

				DrawLineEx(
						shooter_pos, 
						Vector2Add(
							shooter_pos,
							Vector2Scale(shooter_dir, 100)
						),
						4, RED);

				if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
					game_state = TRAVELLING;
				}
				break;
			 }
			case TRAVELLING: {
				shooter_pos = 
					Vector2Add(
						shooter_pos, 
						Vector2Scale(shooter_dir, SHOOTER_SPEED*GetFrameTime()));

				if(shooter_pos.x <= BALL_RADIUS || shooter_pos.x >= WIDTH-BALL_RADIUS)
					shooter_dir.x *= -1;
				
				break;
			}
			case BREAKING: {
				break;
			}
		}
		
		if(IsKeyPressed(KEY_R)) game_state = AIMING;


		DrawCircleV(
				shooter_pos, 
				BALL_RADIUS, 
				BALL_COLORS[shooter_color]
		);

		// lets render the cell of the mouse 
		GridCoord mouse_grid_pos = grid_position_to_coord(&grid, GetMousePosition());
		Vector2 mouse_cell_center = 
			grid_cell_center(
				&grid, 
				mouse_grid_pos.x, 
				mouse_grid_pos.y
			);

		Rectangle cell = {
			.x = mouse_cell_center.x - GRID_SIZE/2,
			.y = mouse_cell_center.y - GRID_SIZE/2,
			.width = GRID_SIZE,
			.height = GRID_SIZE,
		};
		DrawRectangleLinesEx(cell, 4, ORANGE);

		EndDrawing();
	}

	CloseWindow();

	free(ball_store);

	return 0;
}
