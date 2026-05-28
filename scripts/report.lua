local io = require("io")
local json = require("json")

function done(summary, latency, requests)
    local report = json.encode {
        results = {
            requests_per_second = summary.requests / (summary.duration / 1000000),
            megabits_per_second = (summary.bytes * 8) / summary.duration, -- bits / microseconds = megabits / seconds
            errors = summary.errors,
        }
    }

    local file, err = io.open("./data/temp", "w")
    if file then
        file:write(report)
        file:close()
    end
end