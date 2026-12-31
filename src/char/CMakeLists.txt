add_subdirectory(achievementdb)
add_subdirectory(clandb)
add_subdirectory(elementaldb)
add_subdirectory(mercenarydb)
add_subdirectory(petdb)
add_subdirectory(questdb)

add_library(char)

target_sources(char PRIVATE
	"char.cpp"
	"char_clif.cpp"
	"char_cnslif.cpp"
	"char_logif.cpp"
	"char_mapif.cpp"
	"int_achievement.cpp"
	"int_auction.cpp"
	"int_clan.cpp"
	"int_elemental.cpp"
	"int_guild.cpp"
	"int_homun.cpp"
	"int_mail.cpp"
	"int_mercenary.cpp"
	"int_party.cpp"
	"int_pet.cpp"
	"int_quest.cpp"
	"int_storage.cpp"
	"inter.cpp"
    "CharacterDatabases.cpp"
)

if(WIN32)
	target_sources(char PRIVATE
		"char_clif.hpp"
		"char_cnslif.hpp"
		"char.hpp"
		"char_logif.hpp"
		"char_mapif.hpp"
		"int_achievement.hpp"
		"int_auction.hpp"
		"int_clan.hpp"
		"int_elemental.hpp"
		"inter.hpp"
		"int_guild.hpp"
		"int_homun.hpp"
		"int_mail.hpp"
		"int_mercenary.hpp"
		"int_party.hpp"
		"int_pet.hpp"
		"int_quest.hpp"
		"int_storage.hpp"
	)

	set_target_properties(char PROPERTIES FOLDER "Servers")
endif()

target_link_libraries(char PUBLIC
	common
	achievementdb
	clandb
	elementaldb
	mercenarydb
	petdb
	questdb
)

add_executable(char-server "CharacterServerMain.cpp")
target_link_libraries(char-server PRIVATE char)
