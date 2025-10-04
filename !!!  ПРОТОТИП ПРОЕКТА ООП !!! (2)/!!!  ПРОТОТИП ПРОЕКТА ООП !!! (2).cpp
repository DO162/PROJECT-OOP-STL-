#include <iostream> // cout, endl
#include <fstream> // ofstream 
#include <string> // string
#include <windows.h> // HANDLE, COORD, SetConsoleCursorPosition, SetConsoleTextAttribute
#include <conio.h> // _kbhit, _getch
#include <vector> // vector
#include <algorithm> // any_of, rotate
#pragma comment(lib, "winmm.lib") // PlaySoundA 
using namespace std;

// ---------------------- ENUMS ----------------------
enum Color : short {
	BLACK, DARKBLUE, DARKGREEN, TURQUOISE, DARKRED,
	PURPLE, DARKYELLOW, GREY, DARKGREY, BLUE, GREEN,
	CYAN, RED, PINK, YELLOW, WHITE
};

enum Key : short {
	LEFT = 75, RIGHT = 77, UP = 72, DOWN = 80,
	ENTER = 13, SPACE = 32, ESCAPE = 27, BACKSPACE = 8
};

// ---------------------- БАЗОВЫЙ КЛАСС ----------------------
class GameObject {
protected:
	int x;
	int y;
public:
	GameObject(int x = 0, int y = 0) { this->x = x; this->y = y; }
	virtual void draw(HANDLE h) = 0;
	virtual ~GameObject() {}
	int getX() const { return x; }
	int getY() const { return y; }
	void setPosition(int nx, int ny) { x = nx; y = ny; }
};

// ---------------------- КЛАСС ПОЛЯ ----------------------
class GameField {
private:
	int width;
	int height;
public:
	GameField(int width = 70, int height = 25) { this->width = width; this->height = height; }
	int getWidth() const { return width; }
	int getHeight() const { return height; }

	void drawFrame(HANDLE h) {
		SetConsoleTextAttribute(h, Color::RED);
		for (int Y = 0; Y < height; Y++) {
			for (int X = 0; X < width; X++) {
				char s = ' ';
				if (X == 0 || X == width - 1 || Y == 0 || Y == height - 1) s = '#';
				cout << s;
			}
			cout << '\n';
		}
	}
};

// ---------------------- КЛАСС ЯБЛОКА ----------------------
class Apple : public GameObject {
public:
	Apple(int x = 0, int y = 0) { this->x = x; this->y = y; }
	void relocate(const GameField& field, const vector<pair<int, int>>& snakeBody) {
		int nx, ny;
		do {
			nx = rand() % (field.getWidth() - 2) + 1;
			ny = rand() % (field.getHeight() - 2) + 1;
		} while (any_of(snakeBody.begin(), snakeBody.end(),
			[&](auto& part) { return part.first == nx && part.second == ny; }));
		x = nx; y = ny;
	}
	void draw(HANDLE h) {
		COORD c{ x, y };
		SetConsoleCursorPosition(h, c);
		SetConsoleTextAttribute(h, Color::RED);
		cout << 'o';
	}
};

// ---------------------- КЛАСС ЗМЕЙКИ ----------------------
class Snake : public GameObject {
private:
	vector<pair<int, int>> body;
	char headChar;
	char bodyChar;
	int maxLength;
public:
	Snake(int startX, int startY, int maxLength = 0) {
		headChar = '0';
		bodyChar = '*';
		this->maxLength = maxLength;
		body.push_back({ startX, startY });
		x = startX; y = startY;
	}

	int getLength() const { return (int)body.size(); }
	const vector<pair<int, int>>& getBody() const { return body; }

	void growTo(int nx, int ny) {
		if ((int)body.size() < maxLength) {
			body.push_back({ nx, ny });
			x = nx; y = ny;
		}
	}

	void moveTo(int nx, int ny) {
		rotate(body.begin(), body.begin() + 1, body.end());
		body.back() = { nx, ny };
		x = nx; y = ny;
	}

	void draw(HANDLE h) override {
		for (size_t i = 0; i < body.size() - 1; ++i) {
			COORD c{ body[i].first, body[i].second };
			SetConsoleCursorPosition(h, c);
			SetConsoleTextAttribute(h, Color::GREEN);
			cout << bodyChar;
		}
		COORD c{ body.back().first, body.back().second };
		SetConsoleCursorPosition(h, c);
		SetConsoleTextAttribute(h, Color::GREEN);
		cout << headChar;
	}

	bool collidesWithSelf(int nx, int ny) const {
		return any_of(body.begin(), body.end() - 1,
			[&](auto& part) { return part.first == nx && part.second == ny; });
	}
};

// ---------------------- MUSIC MANAGER ----------------------
class MusicManager {
private:
	string bgPath;
	string overPath;
public:
	MusicManager(const string& bgPath = "bg.wav", const string& overPath = "gameover.wav") {
		this->bgPath = bgPath;
		this->overPath = overPath;
	}
	void start() { PlaySoundA(bgPath.c_str(), NULL, SND_ASYNC | SND_LOOP); }
	void stop() { PlaySound(NULL, 0, 0); }
	void playGameOver() { PlaySoundA(overPath.c_str(), NULL, SND_ASYNC); }
};

// ---------------------- ФАЙЛОВЫЙ МЕНЕДЖЕР ----------------------
template<typename T>
class FileManager {
private:
	string filename;
public:
	FileManager(const string& filename) { this->filename = filename; }
	void save(const T& data) {
		ofstream fout(filename, ios::app);
		if (!fout.is_open()) return;
		fout << data << '\n';
		fout.close();
	}
};

// ---------------------- ОСНОВНОЙ КЛАСС ИГРЫ ----------------------
class Game {
private:
	GameField field;
	Snake snake;
	Apple apple;
	MusicManager music;
	FileManager<int> scoresFile;
	FileManager<string> stringFile;
	HANDLE h;
	int dx, dy;
	int sleepTime;
	static const int MAX_LENGTH = 10;
public:
	Game(int w = 70, int hgt = 25)
		: field(w, hgt), snake(w / 2, hgt / 2, 200), apple(0, 0),
		music("C:\\Users\\sdk26\\Downloads\\city-bgm-336601.WAV",
			"C:\\Users\\sdk26\\Downloads\\igra-ne-proidena.WAV"),
		scoresFile("records.txt"), stringFile("records.txt")
	{
		h = GetStdHandle(STD_OUTPUT_HANDLE);
		dx = 1; dy = 0;
		sleepTime = 120;
		CONSOLE_CURSOR_INFO cci{ sizeof(cci), FALSE };
		cci.bVisible = FALSE;
		SetConsoleCursorInfo(h, &cci);
		SetConsoleOutputCP(866);
		srand(time(0));
		apple.relocate(field, snake.getBody());
	}

	void drawInfo() {
		COORD info{ field.getWidth() + 3, 0 };
		SetConsoleOutputCP(1251);
		SetConsoleCursorPosition(h, info);
		SetConsoleTextAttribute(h, Color::RED);
		cout << "Максимальная длина змейки: ";
		SetConsoleTextAttribute(h, Color::WHITE);
		cout << MAX_LENGTH;

		info.Y = 2;
		SetConsoleCursorPosition(h, info);
		SetConsoleTextAttribute(h, Color::RED);
		cout << "Поточная длина змейки: ";
		SetConsoleTextAttribute(h, Color::WHITE);
		cout << snake.getLength();

		info.Y = 4;
		SetConsoleCursorPosition(h, info);
		SetConsoleTextAttribute(h, Color::RED);
		cout << "Количество собранных яблок: ";
		SetConsoleTextAttribute(h, Color::WHITE);
		cout << snake.getLength() - 1;
		SetConsoleOutputCP(866);
	}

	void updateInfo() {
		COORD info{ field.getWidth() + 3, 2 };
		SetConsoleCursorPosition(h, info);
		SetConsoleOutputCP(1251);
		SetConsoleTextAttribute(h, Color::RED);
		cout << "Поточная длина змейки: ";
		SetConsoleTextAttribute(h, Color::WHITE);
		cout << snake.getLength();

		info.Y = 4;
		SetConsoleCursorPosition(h, info);
		SetConsoleTextAttribute(h, Color::RED);
		cout << "Количество собранных яблок: ";
		SetConsoleTextAttribute(h, Color::WHITE);
		cout << snake.getLength() - 1;
		SetConsoleOutputCP(866);
		SetConsoleTextAttribute(h, Color::GREEN);
	}

	void run() {
		system("cls");
		field.drawFrame(h);
		drawInfo();
		apple.draw(h);
		snake.draw(h);
		music.start();

		bool running = true;
		while (running) {
			Sleep(sleepTime);
			if (_kbhit()) {
				int k = _getch(); if (k == 0 || k == 224) k = _getch();
				switch (k) {
				case Key::DOWN: dy = 1; dx = 0; break;
				case Key::UP: dy = -1; dx = 0; break;
				case Key::LEFT: dx = -1; dy = 0; break;
				case Key::RIGHT: dx = 1; dy = 0; break;
				case Key::ESCAPE: running = false; break;
				}
			}
			int nx = snake.getX() + dx;
			int ny = snake.getY() + dy;
			if (nx == 0 || nx == field.getWidth() - 1 || ny == 0 || ny == field.getHeight() - 1) { running = false; break; }
			if (nx == apple.getX() && ny == apple.getY()) {
				snake.growTo(nx, ny);
				updateInfo();
				if (snake.getLength() >= MAX_LENGTH) { running = false; break; }
				apple.relocate(field, snake.getBody());
				apple.draw(h);
			}
			else {
				if (snake.collidesWithSelf(nx, ny)) { running = false; break; }
				COORD cTail{ snake.getBody()[0].first, snake.getBody()[0].second };
				SetConsoleCursorPosition(h, cTail);
				cout << ' ';
				snake.moveTo(nx, ny);
				snake.draw(h);
			}
		}
		gameOver();
	}

	void gameOver() {
		music.stop();
		music.playGameOver();
		int score = snake.getLength() - 1;
		stringFile.save("Apples harvested: " + to_string(score));
		stringFile.save("Length of the snake: " + to_string(snake.getLength()));
		stringFile.save("------------------------------");

		SetConsoleOutputCP(1251);
		system("cls");
		COORD END;
		END.X = 52; END.Y = 15;
		SetConsoleCursorPosition(h, END);
		SetConsoleTextAttribute(h, Color::RED);
		cout << "ИГРА ОКОНЧЕНА!" << endl;
		END.X = 42; END.Y = 17;
		SetConsoleCursorPosition(h, END);
		cout << "Ваш счет: " << score << endl;
		END.Y = 18;
		SetConsoleCursorPosition(h, END);
		cout << "Результат записан в файл records.txt" << endl;
		END.Y = 19;
		SetConsoleCursorPosition(h, END);
		cout << "Нажмите любую клавишу...";
		_getch();
		SetConsoleOutputCP(866);
	}
};

int main() {
	Game game;
	game.run();
	return 0;
}