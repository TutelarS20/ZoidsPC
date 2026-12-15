#pragma once

namespace detail_english {

struct Comment {
    int id;
    const char *text;
};

// VS III disc IDs. These translations supply text where the English patch
// leaves the original Japanese in the detail records.
inline constexpr Comment pilots[] = {
    {0, "The hero of New Century Zero. After meeting Liger Zero, he enters Zoid battles with the Blitz Team."},
    {1, "A Blitz Team warrior with a fierce temper and a headlong fighting style. She tends to get her teammates into trouble."},
    {2, "A freelance Zoid warrior hired by the Blitz Team. He acts as though money is all that matters, but he is kind at heart."},
    {3, "The rich leader of the Champ Team, who buys the best Zoids money can get. He is smitten with Leena, who shows no interest in him."},
    {4, "A prodigy who pilots Berserk Fury, the Zoid known as Ultimate X that the Backdraft Group revived."},
    {5, "A wandering gambler and bounty hunter who pilots Lightning Saix. He takes contracts with different teams and often faces Bit in battle."},
    {6, "Leena's older brother and a former Blitz Team warrior. He finds a red Blade Liger during his travels and later teams up with Naomi."},
    {7, "A master marksman known as the Red Comet. She wins one-on-one battles on her own until Leon helps her and they form a team."},
    {8, "Harry's wealthy older sister collects Zoids. She takes an instant liking to Bit's Liger Zero and challenges him to a Zoid battle."},
    {9, "The elder Tasker sister pilots the high-speed Lightning Saix. She teams up with Jack on Team Lightning."},
    {10, "The younger Tasker sister pilots the high-speed Lightning Saix. She teams up with Jack on Team Lightning."},
    {11, "The leader of the Tigers speaks with a Kansai accent. His team has been on a losing streak since its defeat by the Blitz Team."},
    {12, "A retired Backdraft Group warrior. Altair's orders and an encounter with Bit's team bring him back into Zoid battles."},
    {13, "A Backdraft Group warrior who specializes in aerial combat. She has faced Bit and Jamie several times."},
    {14, "Leader of a Backdraft Group assassination unit. He attacks the heroes on Altair's orders."},
    {15, "No profile is recorded."},
    {16, "Two years after the Death Saurer battle, he has become a skilled Zoid pilot. He joins Guardian Force, a joint Republic and Empire peacekeeping unit."},
    {17, "After the Death Saurer battle, she continues bounty hunting until she joins Van and Thomas in working with Guardian Force."},
    {18, "A Republic captain who rises to colonel. He sees potential in Van and earns his troops' trust on the front line. His father is the Republic's president."},
    {19, "After losing to Van, he wanders with no memory. When his memory returns, Hiltz persuades him to fight again."},
    {20, "An Ancient Zoidian who schemes against Guardian Force. He plans to revive Death Saurer and destroy the world."},
    {21, "An Ancient Zoidian accompanied by the blue Organoid Specula. She specializes in psychic attacks and joins Raven after Hiltz betrays her."},
    {22, "A seasoned Imperial commander from a distinguished military family. He rises from major to colonel and often draws the short straw."},
    {23, "An Imperial lieutenant in Guardian Force and Colonel Schubaltz's younger brother. He built the AI Beek and falls for Fiona at first sight."},
    {24, "The leader of the Desert Alcobaleno bandits. He later helps Van's group out of danger as a member of the Arbalone group."},
    {25, "The only woman in the Desert Alcobaleno bandits. She later helps rescue Van's group as a member of the Arbalone group."},
    {26, "The Guylos Empire's marshal and later regent. He plots to kill Rudolph, claim the throne and revive Death Saurer to rule the world."},
    {27, "He pilots the royal Trinity Liger and fights the Imperial army when it tries to seize Arcadia's space-time transfer device."},
    {28, "One of Arcadia's Three Beast Knights. A conscientious and sometimes overprotective tutor and guardian to Athle, who has Ancient Zoidian ancestry."},
    {29, "One of the Phantom Knights' four elite fighters. He sees Athle as a rival and pilots the three-headed Geno Hydra."},
    {30, "One of the Phantom Knights' four elite fighters. Originally from the Empire, this pilot remains calm under pressure."},
    {31, "A hotheaded but perceptive member of the Republic's Blue Unicorn unit. He is a gifted pilot who can sense a Zoid's intentions."},
    {32, "She joined Blue Unicorn to follow her childhood friend Zan, but has never told him how she feels. An expert shot who struggles under fire."},
    {33, "The commander of Blue Unicorn. His wartime experience drives his dedication to training recruits, though his real talent is tactical command."},
    {34, "A capable Imperial soldier whose superiors overlooked him. His former subordinate Claudia requests his transfer to the Red Tigers."},
    {35, "The son of a wealthy family and a member of the Imperial Red Tigers. He hunts remnants of the Zenebas Empire and considers Zan a rival."},
    {36, "The proud commander of the Imperial Red Tigers comes from an elite military family. Max was once her superior, but now serves under her."},
    {37, "The mastermind behind Terra Geist's plan to restore the Zenebas Empire. He disappeared after fighting Zan and his allies."},
    {38, "A celebrated Zenebas warrior forced out of the army by intrigue. He joins Terra Geist and infiltrates the Republic to steal classified information."},
    {39, "Gard took in this war orphan and trained her as a Zoid pilot. She trusts him completely and repeatedly challenges Zan after losing to his team."},
    {40, "He sought to restore the Zenebas Empire. His fate is unknown after Zan's team defeated him and his Death Saurer."},
    {41, "A Guylos operator who passes intelligence and orders to the Red Tigers. Her occasional mistakes earn a scolding from her superiors."},
    {42, "A Helic Republic operator who relays intelligence and orders to Blue Unicorn. Her diligence earns her teammates' trust."},
    {47, "Van loves Zoids. He meets Fiona, an Ancient Zoidian, and the Organoid Zeke in ancient ruins. Van and Fiona set out together, with Shield Liger as his Zoid."},
    {59, "A first-rate Zoid pilot who repeatedly battles Van and his friends in Saber Tiger and Geno Saurer."},
    {60, "After the Death Saurer battle, he continues working with Guardian Force. Herman puts him at the controls of Ultrasaurus, which he starts treating as his own."},
    {61, "The reliable tactician and mechanic of the Blitz Team. Usually mild-mannered, he becomes Wild Eagle when he breaks the sound barrier in a flying Zoid."},
    {62, "A Tigers member who looks up to Kirkland like a big brother. Their losing streak means dinner is often instant noodles."},
    {63, "A Republic recruit inspired by Zan. He gets his wish to join Blue Unicorn, only to be sent to find a missing squad member on his first mission."},
    {64, "An Imperial soldier who winds up with the Red Tigers. A loner who struggles with teamwork, he makes an unexpectedly good partner for Reiner."},
    {65, "A Terra Geist officer determined to restore Zenebas. He replaces Viper as leader and attacks both the Republic and the Empire."},
    {66, "A wandering Zoid mercenary who becomes a warrior after the worlds merge. He is unaware of the secret in his ancestry."},
    {67, "A girl who joins Zeru after the worlds merge. She has a natural talent for piloting Zoids and is pursued by Terra Geist for unknown reasons."},
    {72, "A legendary Zi Fighter known as the Crimson Gale on Slash Wing. After an incident, he becomes an agent handling cases outside the law."},
    {74, "The only daughter of the president of Zoids manufacturer Zoitec. She asks Arrow to investigate after her father is kidnapped during a Zoid test."},
    {76, "A former Slash Wing pilot and once Arrow's closest friend. A past incident has left him seeking revenge on Arrow."},
    {77, "A former Slash Wing member and Scude's younger sister. Once Arrow's girlfriend, she loses her memory and follows her brother in seeking revenge."},
    {81, "A Blue City Zi Fighter who specializes in close-range melee combat."},
    {82, "A Blue City Zi Fighter who specializes in close-range gun combat."},
    {85, "A Blue City security officer who specializes in close-range melee combat."},
    {86, "A Blue City security officer who specializes in close-range gun combat."},
    {89, "A Junk Zone bandit who specializes in close-range melee combat."},
    {90, "A Junk Zone bandit who specializes in close-range gun combat."},
    {95, "A Mach Storm pilot who dreams of meeting the legendary Zoid. He takes Liger Zero into battle."},
    {96, "She handles odd jobs for Mach Storm. She and RD bicker, but she watches over her childhood friend like an older sister."},
    {97, "Mach Storm's leader and a pilot since RD's father led the team. He pilots Command Wolf AC."},
    {98, "A Mach Storm pilot who dismisses RD as a kid and sees everything in the light most convenient to him. He pilots Boldguard."},
    {99, "A carefree Mach Storm pilot known as Shooting Star Amy. She loves making money and pilots Konig Wolf Mk II."},
    {100, "After RD's team helps him, this boy moves into the Mach Storm office. He dreams of becoming a Zi Fighter like RD."},
    {101, "RD's rival and a calm Savage Hammer pilot. He takes pride in how he fights, even on a team that will do anything to win. He pilots Berserk Fury."},
    {102, "A Savage Hammer pilot whose polite speech masks an arrogant attitude. He pilots Lord Gale."},
    {103, "The strict chief of Blue City security. Criminals fear him and his Gojulas Giga, and he keeps a watchful eye on the city."},
    {104, "A hot-blooded and conscientious security officer working under Gummie. She pilots an Aro Saurer."},
    {105, "A Blue City star and leader of Black Impact. His father, a company president, sponsors the team. He pilots Blade Liger."},
    {106, "A Dralls pilot and Rattle's twin. He knows Sandra and helps her take on Mach Storm. He pilots Dark Spiner."},
    {107, "A Dralls pilot and Malloy's twin. He joins his brother in fighting Mach Storm."},
    {108, "The leader of the Bourne Gang in the Junk Zone and Samantha's husband. He pilots Brachio Rex."},
    {109, "The Bourne Gang's second-in-command. Her Missile Tortoise and Bourne's Brachio Rex are feared throughout the Junk Zone."},
    {110, "A Zi Fighter who seems to know Amy. Obsessed with proving he is the best, he hunts other Zoids in his Saber Tiger Holotech."},
    {111, "A Miracle Circus performer skilled in aerial acrobatics. Her knowledge of Zoids helps her stop one that Matt sends out of control. She pilots Aro Saurer."},
    {112, "Rose City's top Zi Fighter and a veteran known as the King of Destruction. He pilots Geno Saurer."},
    {113, "The imposing leader of a trio from the eastern nation of Sakui, where everyone is raised to be a warrior. He pilots Gravity Wolf."},
    {114, "The most levelheaded of the three warriors from Sakui. He pilots Gravity Saurer."},
    {115, "A quiet warrior from Sakui who dresses like a ninja. He pilots Gravity Saix."},
    {116, "A former Mach Storm pilot and Maskman's friend and rival. Sigma looks up to him, but an incident lands him in prison. He pilots Shadow Fox."},
    {117, "A mechanically gifted, levelheaded Savage Hammer pilot. He admires Blake's independent way of life."},
    {118, "A mysterious gentleman who appears to chair a major corporation. Little else is known about him."},
    {119, "A mechanically gifted, levelheaded Savage Hammer pilot. He admires Blake's independent way of life."},
    {120, "A mysterious gentleman who appears to chair a major corporation. Little else is known about him."},
};

inline constexpr Comment parts[] = {
    {0, "Weapon 000 description."},
    {74, "A long-range weapon for the Snipe Master. It enters sniper mode, leaving the Zoid vulnerable from behind."},
    {79, "A long-range weapon for the Konig Wolf. It enters sniper mode, leaving the Zoid vulnerable from behind."},
    {126, "A mid-range cannon for the Diablo Tiger Alpha."},
    {200, "The Diablo Tiger Alpha's special attack."},
    {201, "The Diablo Tiger Beta's special attack."},
    {255, "A mid-range cannon designed for the Diablo Tiger Beta."},
    {275, "A weapon for the Proto Saber. It enters sniper mode, leaving the Zoid vulnerable from behind."},
    {279, "Lets the Chimera Dragon fly temporarily. The controls change during flight."},
    {281, "Lets the Matrix Dragon fly temporarily. The controls change during flight."},
    {283, "Lets the Energy Liger fly temporarily. The controls change during flight."},
    {284, "Lets the Liger Zero Falcon fly temporarily. The controls change during flight."},
    {285, "Lets the Buster Fury fly temporarily. The controls change during flight."},
    {287, "Lets the Dekalt Dragon fly temporarily. The controls change during flight."},
    {424, "No description is recorded."},
    {425, "No description is recorded."},
    {426, "No description is recorded."},
    {447, "No description is recorded."},
};

inline constexpr Comment zoids[] = {
    {1, "Experimental Type"},
    {4, "Early Type"},
    {21, "Twin Pile Bunker Type"},
    {45, "DCS-J Configuration"},
    {48, "Mk II"},
    {61, "Early Type"},
    {79, "Mk II Build"},
    {87, "Mk II Build"},
    {92, "Mk II Limited"},
    {112, "Upgraded Sturm Tyrann"},
    {181, "Gairyuki"},
    {190, "Heavy Arms Configuration"},
};

template <unsigned N>
const char *find(const Comment (&table)[N], int id)
{
    for (const auto &entry : table)
        if (entry.id == id)
            return entry.text;
    return nullptr;
}
}
