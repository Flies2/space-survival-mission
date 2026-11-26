// Space Survival Mission (versi sederhana + kelas minimal sesuai PPT)
// Kelas: Game, Player, Asteroid, Projectile, ProjectilePool,
//        Command, AttackCommand, ReloadCommand, HealCommand, GameManager
// Pattern: Command, Object Pool, Singleton
// Kontrol: j = attack, r = reload, h = heal, s = skip, q = quit
// Compile: g++ -std=c++11 space_survival_final.cpp -o space_survival
#include <iostream>
#include <string>
using namespace std;

// ============ SINGLETON: GameManager ============
// Hanya ada 1 object, diambil lewat getInstance()
class GameManager
{
private:
    int wave = 1, destroyed = 0, reserveAmmo = 12;
    string state = "Playing"; // Playing / Win / Game Over
    GameManager() {}          // constructor private -> tidak bisa dibuat sembarangan

public:
    GameManager(const GameManager &) = delete;
    static GameManager &getInstance()
    {
        static GameManager gm;
        return gm;
    }
    // getter: hanya untuk membaca data private
    int getWave() { return wave; }
    int getDestroyed() { return destroyed; }
    int getReserveAmmo() { return reserveAmmo; }
    string getState() { return state; }

    void setState(string s) { state = s; }

    void addDestroyed()
    {
        destroyed++;
        if (destroyed % 3 == 0)
            wave++; // tiap 3 asteroid, wave naik
    }
    int takeAmmo(int n) // ambil ammo dari cadangan
    {
        if (n > reserveAmmo)
            n = reserveAmmo;
        reserveAmmo -= n;
        return n;
    }
};

// ============ Asteroid ============
class Asteroid
{
public:
    int distance = 0; // jarak dari pesawat, 0 = menabrak
    bool active = false;

    void spawn()
    {
        distance = 5;
        active = true;
    }
    void update()
    {
        if (active)
            distance--;
    }
};

// ============ Projectile (laser) ============
class Projectile
{
public:
    int pos = 0; // jarak laser dari pesawat
    bool active = false;

    void fire()
    {
        pos = 1;
        active = true;
    }
    void update()
    {
        if (active)
        {
            pos += 2;
            if (pos > 5)
                active = false; // keluar arena -> kembali ke pool
        }
    }
};

// ============ OBJECT POOL: ProjectilePool ============
// 5 projectile dibuat sekali, lalu dipakai berulang kali
class ProjectilePool
{
public:
    Projectile projectiles[5];

    bool get() // ambil projectile yang sedang tidak dipakai
    {
        for (Projectile &p : projectiles)
            if (!p.active)
            {
                p.fire();
                return true;
            }
        return false; // pool habis
    }

    void update()
    {
        for (Projectile &p : projectiles)
            p.update();
    }

    bool hit(int distance) // kena asteroid -> kembali ke pool
    {
        for (Projectile &p : projectiles)
            if (p.active && p.pos >= distance)
            {
                p.active = false;
                return true;
            }
        return false;
    }

    int countActive()
    {
        int c = 0;
        for (Projectile &p : projectiles)
            if (p.active)
                c++;
        return c;
    }
};

// ============ Player ============
class Player
{
public:
    int hp = 100, ammo = 6;
    ProjectilePool pool;
};

// ============ COMMAND: setiap aksi jadi object ============
class Command
{
public:
    virtual void execute(Player &p) = 0;
    virtual ~Command() {}
};

class AttackCommand : public Command
{
public:
    void execute(Player &p)
    {
        if (p.ammo > 0 && p.pool.get())
        {
            p.ammo--;
            cout << "Laser ditembakkan!" << endl;
        }
        else
            cout << "Tidak bisa menembak (ammo habis / laser penuh)" << endl;
    }
};

class ReloadCommand : public Command
{
public:
    void execute(Player &p)
    {
        int got = GameManager::getInstance().takeAmmo(6 - p.ammo);
        p.ammo += got;
        cout << "Reload +" << got << " ammo" << endl;
    }
};

class HealCommand : public Command
{
public:
    void execute(Player &p)
    {
        p.hp += 20;
        if (p.hp > 100)
            p.hp = 100;
        cout << "Heal! HP: " << p.hp << endl;
    }
};

class SkipCommand : public Command
{
public:
    void execute(Player &p)
    {
        cout << "Skip giliran" << endl;
    }
};

// ============ GAME (Game Loop) ============
class Game
{
private:
    GameManager &gm = GameManager::getInstance();
    Player player;
    Asteroid asteroid;
    AttackCommand attack;
    ReloadCommand reload;
    HealCommand heal;
    SkipCommand skip;
    bool running = true;

public:
    // 1. INPUT -> jadikan command
    void processInput()
    {
        char key;
        cout << "\nj=attack r=reload h=heal s=skip q=quit : ";
        if (!(cin >> key) || key == 'q')
        {
            running = false;
            return;
        }

        Command *cmd = nullptr;
        if (key == 'j')
            cmd = &attack;
        else if (key == 'r')
            cmd = &reload;
        else if (key == 'h')
            cmd = &heal;
        else if (key == 's')
            cmd = &skip;
        if (cmd != nullptr)
            cmd->execute(player);
    }

    // 2. UPDATE
    void update()
    {
        if (!asteroid.active)
            asteroid.spawn(); // asteroid baru muncul
        else
            asteroid.update(); // asteroid maju
        player.pool.update();

        if (asteroid.active && player.pool.hit(asteroid.distance))
        {
            cout << "Asteroid hancur!" << endl;
            gm.addDestroyed();
            asteroid.active = false;
        }
        else if (asteroid.active && asteroid.distance <= 0)
        {
            cout << "Pesawat ditabrak! HP -20" << endl;
            player.hp -= 20;
            asteroid.active = false;
        }

        // cek menang / kalah, simpan di gameManager
        if (player.hp <= 0)
            gm.setState("Game Over");
        else if (gm.getWave() >= 3)
            gm.setState("Win");
    }

    // 3. RENDER
    void render()
    {
        cout << "Wave " << gm.getWave() << " | HP " << player.hp
             << " | Ammo " << player.ammo << " (cadangan " << gm.getReserveAmmo() << ")"
             << " | Hancur " << gm.getDestroyed()
             << " | Laser aktif " << player.pool.countActive() << "/5" << endl;

        // posisi asteroid (O), laser (*), pesawat (P)
        if (asteroid.active)
            cout << "Jarak asteroid: " << asteroid.distance << endl;
        else
            cout << "Belum ada asteroid" << endl;

        string field(6, '.');
        for (Projectile &p : player.pool.projectiles)
            if (p.active && p.pos <= 5)
                field[p.pos] = '*';
        if (asteroid.active)
            field[asteroid.distance] = 'O';
        cout << "P" << field << endl;
    }

    // GAME LOOP
    void run()
    {
        cout << "=== SPACE SURVIVAL === (capai wave 3 untuk menang)" << endl;
        render();
        while (running && gm.getState() == "Playing")
        {
            processInput();
            if (!running)
                break;
            update();
            render();
        }

        if (gm.getState() == "Win")
            cout << "Menang!" << endl;
        else if (gm.getState() == "Game Over")
            cout << "GAME OVER" << endl;
        else
            cout << "Game exit" << endl;
    }
};

int main()
{
    // Uji Singleton
    GameManager &a = GameManager::getInstance();
    GameManager &b = GameManager::getInstance();
    a.addDestroyed();
    cout << "Alamat a: " << &a << endl;
    cout << "Alamat b: " << &b << endl;
    cout << "Instance sama? " << (&a == &b ? "Ya" : "Tidak") << endl;
    cout << "destroyed lewat a = " << a.getDestroyed()
         << ", lewat b = " << b.getDestroyed() << endl;

    // Uji Object Pool
    ProjectilePool pool;
    for (int i = 1; i <= 4; i++)
    {
        pool.get();
        int idx = -1;
        for (int k = 0; k < 5; k++)
            if (pool.projectiles[k].active)
                idx = k;
        cout << "Tembakan " << i << " memakai projectile[" << idx
             << "] alamat " << &pool.projectiles[idx] << endl;
        pool.hit(0); // laser kena -> kembali ke pool
    }
    return 0;
}