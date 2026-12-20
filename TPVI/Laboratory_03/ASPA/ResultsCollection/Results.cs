using System.Text.Json;

namespace ResultsCollection
{
    public interface IResultsService
    {
        Dictionary<int, string> GetAll();
        string? GetOne(int k);
        KeyValuePair<int, string> AddNewElement(string new_element);
        KeyValuePair<int, string>? UpdateElement(int k, string new_value);
        KeyValuePair<int, string>? DeleteElement(int k);
    }

    public class Results : IResultsService
    {
        private static readonly object _lock = new();
        private const string file_path = "data/results.json";

        public Dictionary<int, string> GetAll()
        {
            lock (_lock)
            {
                return ReadFromFile();
            }
        }

        public string? GetOne(int k)
        {
            lock (_lock)
            {
                Dictionary<int, string> all_data = ReadFromFile();
                if (all_data.TryGetValue(k, out string? value))
                {
                    return value;
                }
                return null;
            }
        }

        public KeyValuePair<int, string> AddNewElement(string new_element)
        {
            lock (_lock)
            {
                Dictionary<int, string> current_dictionary = ReadFromFile();
                int next_key = current_dictionary.Count == 0 ? 1 : current_dictionary.Keys.Max() + 1;

                current_dictionary.Add(next_key, new_element);
                WriteToFile(current_dictionary);

                return new KeyValuePair<int, string>(next_key, new_element);
            }
        }

        public KeyValuePair<int, string>? UpdateElement(int k, string new_value)
        {
            lock (_lock)
            {
                Dictionary<int, string> current_dictionary = ReadFromFile();
                if (!current_dictionary.ContainsKey(k))
                {
                    return null;
                }

                current_dictionary[k] = new_value;
                WriteToFile(current_dictionary);

                return new KeyValuePair<int, string>(k, new_value);
            }
        }

        public KeyValuePair<int, string>? DeleteElement(int k)
        {
            lock (_lock)
            {
                Dictionary<int, string> current_dictionary = ReadFromFile();
                if (!current_dictionary.TryGetValue(k, out string? deleted_value))
                {
                    return null;
                }

                current_dictionary.Remove(k);
                WriteToFile(current_dictionary);

                return new KeyValuePair<int, string>(k, deleted_value);
            }
        }

        private void WriteToFile(Dictionary<int, string> data)
        {
            Directory.CreateDirectory("data");
            string json = JsonSerializer.Serialize(data);
            File.WriteAllText(file_path, json);
        }

        private Dictionary<int, string> ReadFromFile()
        {
            if (!File.Exists(file_path))
            {
                return new Dictionary<int, string>();
            }

            string readed_json = File.ReadAllText(file_path);
            return JsonSerializer.Deserialize<Dictionary<int, string>>(readed_json) ?? new Dictionary<int, string>();
        }
    }
}