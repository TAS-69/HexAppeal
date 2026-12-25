#pragma once
#include <string>
namespace hex {
inline bool verifiedCreatorVersion(const std::string& digest){
    return digest=="de9b8b3acf79dce35d219cc9daf2f1daf7f6e482950cab389fc2dd4b8f236b32"||
        digest=="9d78133641350e0776667efba765538c72cf37620a69f58cd8d9f8c44843f42b"||
        digest=="331b0e06c89b347bfd08f83e88e83c2f8ba02c7c358dee36199410dd91cffe71"||
        digest=="866a89c16e435eb767e03cc07e22120d599a6f4589fa393cbc1043497848fd35";  // 9.1.51
}
inline bool verifiedSpouseVersion(const std::string& digest){
    return digest=="653a650945ee0fcfd5e3c70bf584b27a860bda88098e58e44abd4715b8df4513"||  // 0.5.0
        digest=="d0e4ee5165becebe75bcb24d253de4eef5b8b67ab1444e8420d82b8cc07f75da"||     // 0.6.0
        digest=="86acd5fdc9898094689753c3c65f7173bc219d84b002d687ec45db46cecfd87b"||     // 0.6.1
        digest=="a03f7fc4d41153f17b6b9dfddfd6025e2780bd6d30ca26de73975f4ebab7cf25";      // 0.7.1
}
}
