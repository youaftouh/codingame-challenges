input = new Scanner(System.in);

ACTION = [U: 'UP', D: 'DOWN', L: 'LEFT', R: 'RIGHT']
END = "GAME_OVER"
RIGHT = "RIGHT"
LEFT = "LEFT"
UP = "UP"
DOWN = "DOWN"

playerIdx = input.nextInt()
nbGames = input.nextInt()
input.nextLine()
d_index = 0
positions = [1,2,3]

// game loop
while (true) {
    gameOver = false
    scores = []
    myScore = []

    3.times {
        line = extractInts(input.nextLine())
        if (it == playerIdx) {
            myScore = line
        } else {
            scores << line
        }
    }
        System.err.println scores

    out = []

    for (i = 0; i < nbGames; ++i) {
        gpu = input.next()
        reg0 = input.nextInt()
        reg1 = input.nextInt()
        reg2 = input.nextInt()
        input.nextInt()
        input.nextInt()
        input.nextInt()
        input.nextInt()


        playerPos = playerIdx == 0 ? reg0 : (playerIdx == 1 ? reg1 : reg2)

        if (!gpu.equals(END)) {
            // Game 1: Hurdle Race
            if (i==0) {
                if (playerPos+3 < gpu.size() && !gpu[playerPos+1..playerPos+3].contains('#')) {
                    out << [positions[0], RIGHT]
                } else if (playerPos+2 < gpu.size() && !gpu[playerPos+1..playerPos+2].contains('#')) {
                    out << [positions[0],DOWN]
                } else if (playerPos+1 < gpu.size() && gpu[playerPos+1]=='#') {
                    out << [positions[0],UP]
                } else {
                    out << [positions[0],LEFT]
                }
            }
            // Game 2: Archery
            else if (i==1) {
                if (Math.abs(reg0) >= Math.abs(reg1)) {
                    (reg0>0) ? out << [positions[1], LEFT] : out << [positions[1], RIGHT]
                } else {
                    (reg1>0) ? out << [positions[1], UP] : out << [positions[1], DOWN]
                }
            }
            // Game 3: Roller Speed Skating
            else if (i==2) {

            }
            // Game 4: Diving
            else {
                out << [positions[2], ACTION[gpu[0]]]

            }
        } else {
            gameOver = true
        }
    }
    if (gameOver) {
        positions[0] = (calcScore(myScore[1], myScore[2]) < calcScore(scores[0][1], scores[0][2]) && calcScore(myScore[1], myScore[2]) < calcScore(scores[1][1], scores[1][2])) ? 3 :
        (calcScore(myScore[1], myScore[2]) >= calcScore(scores[0][1], scores[0][2]) && calcScore(myScore[1], myScore[2]) >= calcScore(scores[1][1], scores[1][2])) ? 1 : 2

        positions[1] = (calcScore(myScore[4], myScore[5]) < calcScore(scores[0][4], scores[0][5]) && calcScore(myScore[4], myScore[5]) < calcScore(scores[1][4], scores[1][5])) ? 3 :
        (calcScore(myScore[4], myScore[5]) >= calcScore(scores[0][4], scores[0][5]) && calcScore(myScore[4], myScore[5]) >= calcScore(scores[1][4], scores[1][5])) ? 1 : 2

        positions[2] = (calcScore(myScore[10], myScore[11]) < calcScore(scores[0][10], scores[0][11]) && calcScore(myScore[10], myScore[11]) < calcScore(scores[1][10], scores[1][11])) ? 3 :
        (calcScore(myScore[10], myScore[11]) >= calcScore(scores[0][10], scores[0][11]) && calcScore(myScore[10], myScore[11]) >= calcScore(scores[1][10], scores[1][11])) ? 1 : 2
    }
    input.nextLine()

    makeDecision(out)
    d_index += 1
}

void makeDecision(out) {
    println out.max{ it[0] }[1]
}
def extractInts( String input ) {
  input.findAll( /\d+/ )*.toInteger()
}
def calcScore(int a, int b) {
    a*3 + b
}