#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>
#include <conio.h>
#include <errno.h>
#include <limits.h>
#include "player.h"
#include "map.h"
#include "utils.h"
#include "adventure.h"
#include "save.h"



#define DAY_HOURS 24

	

	
int main(int argc, char* argv[])
{
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);

	const char* load_filename = NULL;
	unsigned int seed_value = 0;
	int seed_provided = 0;
	int godmode = 0;
	const char* player_name = NULL;
	int help_requested = 0;

	// Разбираем аргументы командной строки.
	for (int i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], "--load") == 0)
		{
			if (i + 1 >= argc || argv[i + 1][0] == '-')
			{
				printf("Ошибка: после --load укажите имя файла.\n");
				return 1;
			}

			load_filename = argv[++i];
		}
		else if (strcmp(argv[i], "--seed") == 0)
		{
			if (i + 1 >= argc || argv[i + 1][0] == '-')
			{
				printf("Ошибка: после --seed укажите целое неотрицательное число.\n");
				return 1;
			}

			char* endptr;
			errno = 0;

			unsigned long parsed_seed = strtoul(argv[++i], &endptr, 10);

			if (errno == ERANGE ||
				endptr == argv[i] ||
				*endptr != '\0' ||
				parsed_seed > UINT_MAX)
			{
				printf("Ошибка: некорректное значение --seed.\n");
				return 1;
			}

			seed_value = (unsigned int)parsed_seed;
			seed_provided = 1;
		}
		else if (strcmp(argv[i], "--godmode") == 0)
		{
			godmode = 1;
		}

		else if (strcmp(argv[i], "--name") == 0)
		{
			if (i + 1 >= argc || argv[i + 1][0] == '-')
			{
				printf("Ошибка: после --name укажите имя персонажа.\n");
				return 1;
			}

			player_name = argv[++i];
		}

		else if (strcmp(argv[i], "--help") == 0)
		{
			help_requested = 1;
		}

		else
		{
			printf("Неизвестный аргумент: %s\n", argv[i]);
			return 1;
		}
	}

	if (help_requested)
	{
		printf("Доступные ключи запуска:\n\n");
		printf("--load <имя_файла>  - загрузить указанное сохранение\n");
		printf("--seed <число>      - зафиксировать зерно генератора случайных чисел\n");
		printf("--godmode           - режим отладки: бесконечные HP и выносливость, сохранение рекордов заблокировано\n");
		printf("--name <имя>        - задать имя создаваемого персонажа без ручного ввода\n");
		printf("--help              - вывести справку и завершить работу\n");

		return 0;
	}

	// Если seed не задан, используем текущее время.
	if (seed_provided)
	{
		srand(seed_value);
	}
	else
	{
		srand((unsigned int)time(NULL));
	}

	int current_day = 1;
	int current_hour = 8;
	Player* player = NULL;
	time_t player_session_start = time(NULL);
	int userAction;

	// Загружаем персонажа, только если указан --load.
	if (load_filename != NULL)
	{
		char save_path[256];

		if (sprintf_s(save_path, sizeof(save_path), "data/%s", load_filename) < 0)
		{
			printf("Ошибка: слишком длинный путь к файлу сохранения.\n");
			return 1;
		}

		if (load_player(
			&player,
			&current_day,
			&current_hour,
			save_path
		))
		{
			player_session_start = time(NULL);
			printf("Персонаж загружен из файла: %s\n", save_path);
		}
	}

	if (player == NULL && player_name != NULL)
	{
		player = create_player(player_name);

		if (player == NULL)
		{
			printf("Не удалось создать персонажа.\n");
			return 1;
		}

		player_session_start = time(NULL);
	}

	printf("Добро пожаловать!\n");

	char item_names[MAX_ITEMS][MAX_NAME_LEN];
	load_item_catalog(item_names, "data/items.txt");

	while (1) {
		if (player != NULL) {
			printf("\n=== ПЕРВЫЕ ШАГИ ВЕСЁЛОГО ФЕРМЕРА. Здарова, %s ===\n", player->name);
		}
		else {
			printf("\n=== ПЕРВЫЕ ШАГИ ВЕСЁЛОГО ФЕРМЕРА ===\n");
		}
		printf(" 0. Выйти из игры\n");
		printf(" 1. Создать / пересоздать персонажа\n");
		printf(" 2. Карточка персонажа\n");
		printf(" 3. Управление временем и режим дня\n");
		printf(" 4. Поработать на ферме\n");
		printf(" 5. Проверить инвентарь\n");
		printf(" 6. Положить предмет в инвентарь\n");
		printf(" 7. Выбросить предмет\n");
		printf(" 8. Проверить соседние слоты\n");
		printf(" 9. Поиск предмета в рюкзаке по названию\n");
		printf("10. Записать состояние в дневник фермера (diary.txt)\n");
		printf("11. Оценка рюкзака у скупщика\n");
		printf("12. Отправиться в приключение\n");
		printf("13. Купить подсумок (+%d к вместимости, цена %d золота)\n", POUCH_CAPACITY_BONUS, POUCH_PRICE);
		printf("14. [S] Сохранить персонажа\n");
		printf("15. [L] Загрузить персонажа\n");
		printf("16. [P] Показать статистику\n");
		if (!safe_scan("%d", &userAction)) { // Главное меню защищено от ввода букв
			continue;
		}
		if (player == NULL && userAction >= 2 && userAction <= 13) {
			printf("Сначала создайте персонажа!\n");
			continue;
		}

		switch (userAction) {
		case 0:
			if (player != NULL)
			{
				player->stats.total_play_time +=
					difftime(time(NULL), player_session_start);
			}

			printf("Выход из игры. Возвращайтесь ещё!\n");
			free_player(&player);
			return 0;

		case 1: {
			if (player != NULL) {
				int answer;

				printf("Персонаж уже существует. Вы уверены, что хотите удалить его и создать нового?\n");
				printf("1 — Да, пересоздать\n");
				printf("0 — Нет, вернуться в меню\n");

				if (!safe_scan("%d", &answer)) {
					break;
				}

				if (answer != 1) {
					printf("Пересоздание отменено.\n");
					break;
				}

				player->stats.total_play_time +=
					difftime(time(NULL), player_session_start);

				free_player(&player);
			}

			player = create_player(player_name);

			if (player == NULL) {
				printf("Не удалось создать персонажа.\n");
			}
			else {
				player_session_start = time(NULL);
			}

			break;
		}

		case 2:
		
			show_player(player);

			printf("Дата: %d день\n", current_day);
			printf("Время: %02d:00\n", current_hour);

			printf("Инвентарь:\n");
			for (int i = 0; i < INVENTORY_SIZE; i++) {
				int item_id = player->backpack.slots[i];
				 
				if (item_id >= 0 && item_id < MAX_ITEMS) {
					printf("  Слот %d: %s\n", i, item_names[item_id]);
				}
				else {
					printf("  Слот %d: Неизвестный предмет\n", i);
				}
			}
			break;

		case 3: {
			int time_action;

			printf("\n===== РЕЖИМ ДНЯ =====\n");
			printf("1. Посмотреть на часы\n");
			printf("2. Пропустить время (Ждать)\n");
			printf("3. Отдых (Лечь спать)\n");
			printf("0. Назад\n");
			printf("Ваш выбор: ");

			if (!safe_scan("%d", &time_action)) break;

			switch (time_action) {
			case 1:
				printf("Текущее время: %d день, %02d:00\n",
					current_day, current_hour);
				break;

			case 2: {
				int wait_hours;

				printf("На сколько часов хотите подождать? ");
				if (!safe_scan("%d", &wait_hours)) break;

				if (wait_hours <= 0) {
					printf("Нужно подождать хотя бы 1 час!\n");
					break;
				}

				if (current_hour >= 2 && current_hour < 8) {
					printf("Сейчас время отдыха. Лучше поспать!\n");
					break;
				}

				int hours_until_night;

				if (current_hour == 2) {
					hours_until_night = 0;
				}
				else if (current_hour < 2) {
					hours_until_night = 2 - current_hour;
				}
				else {
					hours_until_night = 24 - current_hour + 2;
				}

				if (wait_hours > hours_until_night) {
					printf("Нельзя ждать дальше ближайших 02:00!\n");
					break;
				}

				current_hour += wait_hours;

				if (current_hour >= DAY_HOURS) {
					current_day += current_hour / DAY_HOURS;
					current_hour %= DAY_HOURS;
				}

				printf("Вы подождали %d ч. Теперь: %d день, %02d:00\n",
					wait_hours, current_day, current_hour);

				break;
			}

			case 3:
				current_day++;
				current_hour = 8;

				player->hp = player->max_hp;
				player->stamina = player->max_stamina;

				printf("\nВы хорошо отдохнули!\n");
				printf("Наступил новый день: %d, 08:00\n", current_day);
				printf("Здоровье и выносливость полностью восстановлены!\n");
				break;

			case 0:
				break;

			default:
				printf("Неверный пункт меню!\n");
				break;
			}

			break;
		}

		case 4: {
			int work_hours;
			printf("Сколько часов вы хотите потратить на работу? ");

			if (!safe_scan("%d", &work_hours)) break; // Безопасно считываю количество рабочих часов, при ошибке возвращаюсь обратно
			if (work_hours <= 0) {
				printf("Ошибка: Нельзя работать 0 или меньше часов. Введите заново число.\n");
				break;
			}

			if (current_hour >= 2 && current_hour < 8) {
				printf("Сейчас время отдыха. Сначала необходимо поспать!\n");
				break;
			}

			int hours_until_2am = (current_hour < 2)
				? 2 - current_hour
				: 26 - current_hour;

			if (work_hours >= hours_until_2am) {
				printf("Нельзя работать до 02:00 или позже. Уменьшите количество часов.\n");
				break;
			}

			current_hour += work_hours;

			if (current_hour >= DAY_HOURS) { // Если текущий час прошёл сквозь количество часов в день тоооо 
				current_day += current_hour / DAY_HOURS; // Добавляю к текущему дню результат деления текущего часа от часов в день
				current_hour %= DAY_HOURS; // Пишу текущее время через остаток от деления 
			}
			printf("Вы успешно поработали в течение %d ч.!\n", work_hours);
			break;
		}

		case 5:
			printf("\n--- СОДЕРЖИМОЕ ИНВЕНТАРЯ ---\n");
			printf("Вес рюкзака: %d/%d\n",
				player->backpack.current_weight,
				player->backpack.max_capacity);

			printf("Состояние: %s\n",
				player->backpack.load_state == LIGHT ? "Налегке" :
				player->backpack.load_state == NORMAL ? "Норма" : "Перегруз");

			for (int i = 0; i < INVENTORY_SIZE; i++) {
				int item_id = player->backpack.slots[i];

				if (item_id >= 0 && item_id < MAX_ITEMS) {
					printf("Слот %d: [%d] - %s (%d ед. веса)\n",
						i, item_id, item_names[item_id],
						get_item_weight(item_id));
				}
				else {
					printf("Слот %d: Некорректный ID предмета\n", i);
				}
			}
			break;

		case 6: {
			int slot;
			int item_id;

			printf("Выберите слот инвентаря (0-%d): ", INVENTORY_SIZE - 1);
			if (!safe_scan("%d", &slot)) break;

			if (slot < 0 || slot >= INVENTORY_SIZE) { // Индекс слота не может быть ниже нуля или переходить дальше размера инвентаря
				printf("Ошибка: Неверный индекс слота!\n");
				break;
			}

			printf("Введите ID предмета (%d-%d): ", ID_EMPTY, ID_CHAINSAW);
			if (!safe_scan("%d", &item_id)) break;

			if (item_id < ID_EMPTY || item_id > ID_CHAINSAW) { // Нельзя ввести ID предмета ниже значения 0 и 9, упираемся на то что ID предметов расположены от 0 до 9
				printf("Ошибка: Такого предмета не существует!\n");
				break;
			}

			player->backpack.slots[slot] = item_id;
			update_backpack(&player->backpack);
			printf("Предмет с ID %d успешно положен в слот %d.\n", item_id, slot);
			break;
		}

		case 7: {
			int slot;
			printf("Какой предмет выбросить? (0-%d): ", INVENTORY_SIZE - 1);
			if (!safe_scan("%d", &slot)) break;

			if (slot < 0 || slot >= INVENTORY_SIZE) {
				printf("Ошибка: Неверный индекс слота!\n");
				break;
			}

			player->backpack.slots[slot] = ID_EMPTY; // Записываю в ячейку значение ID_EMPTY, т.е. 0 и избавляемся так от предмета.
			update_backpack(&player->backpack);
			printf("Предмет %d выброшен.\n", slot);
			break;
		}

		case 8: {
			int item_a;
			int item_b;
			int found = 0; // Переменная, нужная чтобы зафиксировать соседние слоты

			printf("Введите ID первого предмета. ");
			if (!safe_scan("%d", &item_a)) break;

			printf("Введите ID второго предмета. ");
			if (!safe_scan("%d", &item_b)) break;

			if (item_a < ID_EMPTY || item_a > ID_CHAINSAW ||
				item_b < ID_EMPTY || item_b > ID_CHAINSAW) {
				printf("Ошибка: Некорректный ID предмета!\n");
				break;
			}

			for (int i = 0; i < INVENTORY_SIZE - 1; i++) {
				if ((player->backpack.slots[i] == item_a && player->backpack.slots[i + 1] == item_b) || // Проверяем два варианта расположения вещей
					(player->backpack.slots[i] == item_b && player->backpack.slots[i + 1] == item_a)) {
					printf("Предметы лежат в слотах %d и %d.\n", i, i + 1);
					found = 1;
				}
			}
			if (!found) {
				printf("Эти предметы не лежат в соседних слотах инвентаря.\n");
			}
			break;
		}

		case 9: {
			char search_name[MAX_NAME_LEN];
			printf("Введите название предмета для поиска: ");
			if (!safe_scan("%31s", search_name)) break;
			int ch;
			while ((ch = getchar()) != '\n' && ch != EOF) {
			}

			int target_id = find_item_id(item_names, search_name);

			if (target_id == -1) {
				printf("Предмета с названием \"%s\" нет в каталоге игры.\n", search_name);
				break;
			}

			int found_slots = 0;
			printf("Результаты поиска для \"%s\" (ID %d):\n", search_name, target_id);
			for (int i = 0; i < INVENTORY_SIZE; i++) {
				if (player->backpack.slots[i] == target_id) {
					printf("-> Найдено в слоте %d\n", i);
					found_slots++;
				}
			}

			if (found_slots == 0) {
				printf("Такого предмета сейчас нет в вашем рюкзаке.\n");
			}
			break;
		}

		case 10: {
			printf("\n--- СВОДКА ДЛЯ ДНЕВНИКА ---\n");
			printf("Фермер: %s\n", player->name);
			printf("Время: %d день, %d час\n", current_day, current_hour);
			printf("Содержимое рюкзака:\n");

			for (int i = 0; i < INVENTORY_SIZE; i++) {
				int item_id = player->backpack.slots[i];

				if (item_id >= 0 && item_id < MAX_ITEMS) {
					printf("  Слот %d: %s\n", i, item_names[item_id]);
				}
				else {
					printf("  Слот %d: Неизвестный предмет\n", i);
				}
			}

			printf("---------------------------\n");

			if (save_player_diary(player, current_day, current_hour, item_names)) {
				printf("Запись добавлена в дневник!\n");
			}
			else {
				printf("Не удалось сохранить запись в дневник!\n");
			}

			break;
		}

		case 11: {
			if (value_inventory(player->backpack.slots, item_names)) {
				printf("\nВедомость успешно сохранена в файл output.txt!\n");

				FILE* f_out_read = fopen("data/output.txt", "r");
				if (f_out_read != NULL) {
					char line[128];
					printf("\n--- СОДЕРЖИМОЕ ФАЙЛА OUTPUT.TXT ---\n");
					while (fgets(line, sizeof(line), f_out_read) != NULL) {
						printf("%s", line);
					}
					printf("-----------------------------------\n");
					fclose(f_out_read);
				}
				else {
					printf("Не удалось открыть output.txt для чтения!\n");
				}
			}
			else {
				printf("Не удалось создать файл output.txt!\n");
			}
			break;
		}

		case 12:
			adventure(player, &current_day, &current_hour, item_names, godmode);
			break;

		case 13:
			if (player->gold < POUCH_PRICE)
			{
				printf("Недостаточно золота! Нужно %d монет.\n", POUCH_PRICE);
				break;
			}

			player->gold -= POUCH_PRICE;
			player->backpack.max_capacity += POUCH_CAPACITY_BONUS;
			update_backpack(&player->backpack);

			printf("Вы купили подсумок! Вместимость рюкзака: %d\n",
				player->backpack.max_capacity);
			printf("Осталось золота: %d\n", player->gold);
			break;

		case 14:
			if (godmode)
			{
				printf("Сохранение недоступно в режиме GODMODE!\n");
				break;
			}

			if (player != NULL)
			{
				player->stats.total_play_time +=
					difftime(time(NULL), player_session_start);

				player_session_start = time(NULL);
			}

			save_player(player, current_day, current_hour, "data/save.txt");
			break;

		case 15: {
			double session_time = 0;

			if (player != NULL)
			{
				session_time = difftime(time(NULL), player_session_start);

				player->stats.total_play_time += session_time;
			}

			int loaded = load_player(
				&player,
				&current_day,
				&current_hour,
				"data/save.txt"
			);

			if (loaded && player != NULL)
			{
				player->stats.total_play_time += session_time;
			}

			player_session_start = time(NULL);
			break;
		}

		case 16:
			if (player != NULL)
			{
				player->stats.total_play_time +=
					difftime(time(NULL), player_session_start);

				player_session_start = time(NULL);
			}

			show_stats(player);
			break;

		default:
			printf("Неверный пункт меню. Попробуйте еще раз.\n");
			break;
		}

	}

	return 0;
}
