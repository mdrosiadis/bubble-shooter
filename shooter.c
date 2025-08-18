#include "raylib.h"
#include "raymath.h"

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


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
#define MAX_BALLS_PER_ROW 20

typedef struct grid {
	Row rows[MAX_GRID_SIZE];
	Vector2 offset;
	Side first_row_side;
	int n_rows;

} Grid;

int N_COLS = 5;
const int GRID_SIZE = 55;
const int BALL_GAP = 2;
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


Vector2 grid_cell_center(Grid *grid, GridCoord coord) {
	return (Vector2) {
		.x = coord.x * GRID_SIZE + grid_xoff_at_y(grid, coord.y) + grid->offset.x + GRID_SIZE/2,
		.y = coord.y * GRID_SIZE + grid->offset.y + GRID_SIZE/2,
	};
}

GridCoord grid_position_to_coord(Grid *grid, Vector2 pos) {
	Vector2 proj_pos = Vector2Subtract(pos, grid->offset);

	int y = floorf(proj_pos.y / GRID_SIZE);
	int x = floorf((proj_pos.x - grid_xoff_at_y(grid, y)) / GRID_SIZE);

	return (GridCoord){.x = x, .y = y};
}


int grid_get_neighboors(Grid *grid, GridCoord coords, GridCoord neighs[6]) {
	int n = 0;
	int sd = grid_side_at_y(grid, coords.y);

	int nei_offset = sd == RIGHT ? 0: -1;

#define ADD_NEIGHBOR(x, y) if((x) >= 0 && (x) < BALLS_PER_ROW && (y) >= 0 && (y) < grid->n_rows) neighs[n++] = (GridCoord){(x), (y)}

	ADD_NEIGHBOR(coords.x-1, coords.y); // left
	ADD_NEIGHBOR(coords.x+1, coords.y); // right

	ADD_NEIGHBOR(coords.x+0 + nei_offset, coords.y-1); // Up left
	ADD_NEIGHBOR(coords.x+1 + nei_offset, coords.y-1); // Up right

	ADD_NEIGHBOR(coords.x+0 + nei_offset, coords.y+1); // Down left
	ADD_NEIGHBOR(coords.x+1 + nei_offset, coords.y+1); // Down right
	
#undef ADD_NEIGHBOR

	return n;
}


void highlight_cell(Grid *grid, GridCoord coord, Color color) {

	Vector2 center = grid_cell_center(grid, coord);

	Rectangle cell = {
		.x = center.x - GRID_SIZE/2,
		.y = center.y - GRID_SIZE/2,
		.width = GRID_SIZE,
		.height = GRID_SIZE,
	};

	DrawRectangleLinesEx(cell, 4, color);
}

enum {
	AIMING,
	TRAVELLING,
	BREAKING,
} game_state;


Ball ball_store[MAX_GRID_SIZE][MAX_BALLS_PER_ROW];
Row get_next_row() {
	static int next = 0;

	Row ret;
	ret.balls = ball_store[next];

	next++;
	if(next >= MAX_GRID_SIZE) next = 0;

	// empty row
	for(int i=0; i < BALLS_PER_ROW; i++) ret.balls[i] = BALL_EMPTY;

	return ret;
}

bool dfs_visited[MAX_GRID_SIZE][MAX_BALLS_PER_ROW];
void _grid_dfs(Grid *grid, GridCoord coord, bool same_colors) {
	dfs_visited[coord.y][coord.x] = 1;

	Ball me = grid->rows[coord.y].balls[coord.x];
	GridCoord neighs[6];
	int n_neighs = grid_get_neighboors(grid, coord, neighs);


	for(int i=0; i < n_neighs; i++) {
		GridCoord nei = neighs[i];
		Ball nei_ball = grid->rows[nei.y].balls[nei.x];

		if(!dfs_visited[nei.y][nei.x] && (same_colors ? nei_ball == me : nei_ball != BALL_EMPTY))
			_grid_dfs(grid, nei, same_colors);

	}
}

int break_dfs(Grid *grid, GridCoord coord, GridCoord *out) {
	memset(dfs_visited, 0, sizeof(dfs_visited));

	_grid_dfs(grid, coord, true);

	int n = 0;

	for(int y=0; y < grid->n_rows; y++) {
		for(int x=0; x < BALLS_PER_ROW; x++) {
			if(dfs_visited[y][x]) out[n++] = (GridCoord){ x, y};
		}
	}

	return n;
}

int fall_dfs(Grid *grid, GridCoord *out) {
	memset(dfs_visited, 0, sizeof(dfs_visited));
	for(int x=0; x < BALLS_PER_ROW; x++) {
		GridCoord p = {x, 0};
		if(!dfs_visited[0][x] && grid->rows[0].balls[x] != BALL_EMPTY) _grid_dfs(grid, p, false);
	}

	int n = 0;

	for(int y=0; y < grid->n_rows; y++) {
		for(int x=0; x < BALLS_PER_ROW; x++) {
			if(!dfs_visited[y][x]) out[n++] = (GridCoord){ x, y};
		}
	}

	return n;
} 
		

Vector2 shooter_pos;
Vector2 shooter_dir;
Ball shooter_color;

void create_new_shooter() {
	shooter_pos = (Vector2){.x = WIDTH / 2, .y = HEIGHT - GRID_SIZE};
	shooter_color = randint(1, 5);

	game_state = AIMING;
}



int main(void) {
	Grid grid = {
		.n_rows = 5,
		.offset = {.x = 30, .y = 0},
	};

	for(int i=0; i < grid.n_rows; i++) {
		grid.rows[i] = get_next_row();

		for(int bi=0; bi < BALLS_PER_ROW; bi++) 
			grid.rows[i].balls[bi] = randint(0, 5);
	}

	game_state = AIMING;

	create_new_shooter();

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
		//
		Vector2 highlight_pos = game_state == AIMING ? GetMousePosition() : shooter_pos;

		if(game_state == TRAVELLING) {
			GridCoord shooter_cell_pos = grid_position_to_coord(&grid, shooter_pos);
			GridCoord neighs[6];

			int n_neighs = grid_get_neighboors(&grid, shooter_cell_pos, neighs);

			bool collided = false;

			for(int i=0; i < n_neighs; i++) {
				GridCoord nei = neighs[i];
				Ball nei_cell_ball = grid.rows[nei.y].balls[nei.x];

				// we can't collide with empty space
				if(nei_cell_ball == BALL_EMPTY) continue;

				Vector2 ball_center = grid_cell_center(&grid, nei);
				float dist = Vector2Distance(ball_center, shooter_pos);

				// if there is not a collision, ignore
				if(dist > 2 * BALL_RADIUS ) continue;


				// let's now check if we should break cells
				collided = true;

				break;
				// else
				// 	highlight_cell(&grid, nei, WHITE);

			}

			if(!collided && shooter_pos.y <= BALL_RADIUS) {
				collided = true;
			}

			if(collided) {
				shooter_pos = grid_cell_center(&grid, shooter_cell_pos);

				if(shooter_cell_pos.y >= grid.n_rows) {
					grid.rows[grid.n_rows++] = get_next_row();
				}

				if(shooter_cell_pos.x < 0) shooter_cell_pos.x = 0;

				grid.rows[shooter_cell_pos.y].balls[shooter_cell_pos.x] = shooter_color;

				GridCoord result[BALLS_PER_ROW*MAX_GRID_SIZE];

				int n = break_dfs(&grid, shooter_cell_pos, result);

				// destroy broken balls
				if(n >= 3) {
					for(int i = 0; i < n; i++) {
						GridCoord nei = result[i];
						grid.rows[nei.y].balls[nei.x] = BALL_EMPTY;
					}


				}

				// check for fallen balls
				n = fall_dfs(&grid, result);

				// clear empty balls
				for(int i = 0; i < n; i++) {
					GridCoord nei = result[i];
					grid.rows[nei.y].balls[nei.x] = BALL_EMPTY;
				}

				create_new_shooter();
			}
 

		}


		EndDrawing();
	}

	CloseWindow();

	return 0;
}
