#include <iostream>
#include <pqxx/pqxx>
#include <memory>

class controlClient {
public:
	controlClient(std::string connectionLine) {
		this->connectium = std::make_unique<pqxx::connection>(connectionLine);
		if(!this->connectium->is_open()){
			throw std::invalid_argument("Net connekta k baze!");
		}
		std::cout << "Uspeshno podkluchilis!" << std::endl;
	};
	void createTables() {
		pqxx::work tx(*this->connectium);

		tx.exec(R"(
		CREATE TABLE IF NOT EXISTS client(
		id INT PRIMARY KEY, 
		name VARCHAR(100), 
		surname VARCHAR(100), 
		email VARCHAR(100));
		)");

		tx.exec(R"(
		CREATE TABLE IF NOT EXISTS phone(
		id INT PRIMARY KEY, 
		number INT, 
		client_id INT, 
		FOREIGN KEY(client_id)REFERENCES client(id));
		)");

		tx.commit();
		std::cout << "Tablicsa clientov i telefonov sozdana ili uzhe suschestvuet!" << std::endl;
	};

	void addClient(int id, std::string name, std::string surname, std::string email) {
		pqxx::work tx(*this->connectium);

		tx.exec_params(R"(
		INSERT INTO client (id, name, surname, email)
		VALUES ($1, $2, $3, $4)
		ON CONFLICT (id) DO NOTHING
		)", id, name, surname, email);

		tx.commit();
		std::cout << "Client "<<name<<" "<< surname << " dobavlen(a)!" << std::endl;
	};

	void addPhone(int id, int number, int client_id) {
		pqxx::work tx(*this->connectium);

		tx.exec_params(R"(
		INSERT INTO phone (id, number, client_id)
		VALUES ($1, $2, $3)
		ON CONFLICT (id) DO NOTHING
		)", id, number, client_id);

		tx.commit();
		std::cout << "Telefon " << number << " klienty " << client_id << " dobavlen!" << std::endl;
	};

	void clientUpdate(std::string name, std::string surname, std::string email, int id) {
		pqxx::work tx(*this->connectium);

		tx.exec_params(R"(
		UPDATE client
		SET name = $1, 
        surname = $2,
		email = $3
		WHERE id = $4
		)", name, surname, email, id);

		tx.commit();
		std::cout << "Stal klient " << name << " " << surname << " " << email << std::endl;
	}

	void phoneDelete(int idPhone) {
		pqxx::work tx(*this->connectium);

		tx.exec_params(R"(
		DELETE FROM phone
		WHERE id = $1
		)", idPhone);

		tx.commit();
		std::cout << "Telefon udalen!" << std::endl;
	};

	void clientDelete(int idClient){
		pqxx::work tx(*this->connectium);

		tx.exec_params(R"(
		DELETE FROM client
		WHERE id = $1
		)", idClient);

		tx.commit();
		std::cout << "Klient s id: " << idClient << " udalen!" << std::endl;
	}

	pqxx::result clientSearch(std::string name, std::string surname, std::string email, int number) {
		pqxx::work tx(*this->connectium);
		return tx.exec_params(R"(
		SELECT client.name, client.surname, client.email, phone.number
		FROM client
		LEFT JOIN phone ON client.id = phone.client_id
		WHERE client.name = $1
		OR client.surname = $2
		OR client.email = $3
		OR phone.number = $4
		)", name, surname, email, number);

		tx.commit();
	};

private:
	std::unique_ptr<pqxx::connection> connectium;
};

int main(){
  try{
	  std::string connectiumLinum = "host=localhost port=5432 dbname=CMakeDB user=postgres password=Zhenya92SQL";
	  controlClient request(connectiumLinum);
	  request.createTables();
	  request.addClient(1, "Masha", "Ivanova", "MashaIvanova@mail.ru");
	  request.addClient(2, "Serezha", "Petrov", "SerezhaPetrov@mail.ru");
	  request.addPhone(1, 8917, 1);
	  request.addPhone(2, 8927, 1);
	  request.addPhone(3, 8960, 2);
	  request.clientUpdate("Misha", "Sidorov", "MishaSidorov@mail.ru", 2);
	  request.phoneDelete(3);
	  request.clientDelete(2);

	  pqxx::result rs = request.clientSearch("", "Ivanova", "", 0000);

	  for (auto const& row : rs) {
		  std::cout << "Imya: " << row["name"].as<std::string>()
			  << ", Familiya: " << row["surname"].as<std::string>()
			  << ", Pochta: " << row["email"].as<std::string>()
			  << ", Telefon: " << row["number"].as<int>() << std::endl;
	  };
  }
  catch (const std::invalid_argument& e) {
	  std::cout << "Oshibka! " << e.what() << std::endl;
  }
  catch(const std::exception &e){
	  std::cout << "Oshibka " <<e.what()<< std::endl;
  }
  return 0;
}